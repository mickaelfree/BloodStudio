#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sample the Linux GTK self-test process tree. The wall time includes scripted waits."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import re
import sys
import signal
import statistics
import subprocess
import tempfile
import time

BUILD = Path(__file__).resolve().parents[1] / "build"
EDITOR = BUILD / "BloodStudio"
HELPER = BUILD / "bloodstudio-luau"
INTERVAL = 0.005
TIMEOUT = 120
PROC = Path("/proc")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def tree(pid):
    """Include subprocesses started by any thread, counting each process only once."""
    todo = [pid]
    seen = set()
    while todo:
        current = todo.pop()
        if current in seen:
            continue
        seen.add(current)
        path = PROC / str(current)
        yield path
        try:
            for task in (path / "task").iterdir():
                try:
                    children = (task / "children").read_bytes()
                except (FileNotFoundError, ProcessLookupError):
                    continue
                todo.extend(map(int, children.split()))
        except (FileNotFoundError, ProcessLookupError):
            continue


def matches(path, binary):
    try:
        return (path / "exe").samefile(binary)
    except (FileNotFoundError, ProcessLookupError):
        return False


def sample(editor):
    rss = pss = count = 0
    helper_seen = False
    for process in tree(editor):
        try:
            lines = (process / "smaps_rollup").read_bytes().splitlines()
        except (FileNotFoundError, ProcessLookupError):
            # A subprocess can exit between discovery and the read.
            continue
        fields = {line.split()[0]: int(line.split()[1])
                  for line in lines if line.startswith((b"Rss:", b"Pss:"))}
        if b"Rss:" not in fields or b"Pss:" not in fields:
            continue
        rss += fields[b"Rss:"]
        pss += fields[b"Pss:"]
        count += 1
        if process.name != str(editor) and matches(process, HELPER):
            helper_seen = True
    return rss, pss, count, helper_seen


def binary_input(links=False):
    # Use the same reviewed fixture and trace as test_binary_preview.
    sys.path.insert(0, str(BUILD.parent / "tests"))
    try:
        if links:
            from test_binary_links import link_fixture
            return link_fixture()
        from test_binary_pivots import pivot_fixture
        return pivot_fixture()
    finally:
        sys.path.pop(0)


def verify_binary(path, before, content, log, helper_samples):
    if (path.is_symlink() or path.stat().st_ino != before.st_ino
            or path.stat().st_mtime_ns != before.st_mtime_ns or path.read_bytes() != content):
        raise SystemExit("The binary input changed during inspection")
    if helper_samples:
        raise SystemExit("Luau was observed during read-only inspection")
    if log.splitlines().count(b"Binary preview passed") != 1:
        raise SystemExit("Missing successful binary preview trace")
    frames = re.findall(rb"^Shm buffers committed: ([0-9]+)$", log, re.M)
    if len(frames) != 1 or int(frames[0]) < 1:
        raise SystemExit("The test display did not confirm presentation")
    return int(frames[0])


def run(wrapper, fusion=False, render=False, fixture=None):
    with tempfile.TemporaryDirectory(prefix="bloodstudio-measure-") as directory:
        root = Path(directory)
        env = dict(os.environ, HOME=directory, GTK_A11Y="none", GSETTINGS_BACKEND="memory",
                   GSK_RENDERER="cairo", GTK_THEME="Adwaita:dark")
        for kind in ("CACHE", "CONFIG", "DATA", "STATE"):
            path = root / kind.lower()
            path.mkdir(mode=0o700)
            env[f"XDG_{kind}_HOME"] = str(path)
        # Keep the actual desktop runtime directory when no wrapper was requested.
        if wrapper:
            env["XDG_RUNTIME_DIR"] = directory
        env.pop("BLOODSTUDIO_RENDER_TEST", None)
        if render:
            env["BLOODSTUDIO_RENDER_TEST"] = "1"
        command = ([wrapper] if wrapper else []) + [EDITOR, "--fusion-test" if fusion else "--self-test", directory]
        marker = b"Fusion OK: " if fusion else b"BloodStudio test: "
        extra = {}
        if fixture is not None:
            name, content, _ = fixture
            place = root / name
            place.write_bytes(content)
            before = place.stat()
            env.update(OFFSCREEN_DEBUG="1", G_DEBUG="fatal-criticals")
            command = [wrapper, EDITOR, "--self-test-binary", place]
            marker = b"Binary preview passed"
        times = []
        peak_rss = peak_pss = max_processes = helper_samples = 0
        editor = None
        with tempfile.TemporaryFile(dir=root) as log:
            started = time.monotonic()
            proc = subprocess.Popen(command, cwd=root, env=env, stdin=subprocess.DEVNULL,
                                    stdout=log, stderr=log, start_new_session=True)
            try:
                while proc.poll() is None:
                    tick = time.monotonic()
                    if tick - started > (270 if render else TIMEOUT):
                        raise SystemExit("GTK self-test timed out")
                    if editor is None:
                        editor = next((int(p.name) for p in tree(proc.pid) if matches(p, EDITOR)), None)
                    if editor is not None and matches(PROC / str(editor), EDITOR):
                        rss, pss, count, helper_seen = sample(editor)
                        if count:
                            times.append(tick)
                            peak_rss = max(peak_rss, rss)
                            peak_pss = max(peak_pss, pss)
                            max_processes = max(max_processes, count)
                            helper_samples += int(helper_seen)
                    time.sleep(max(0, tick + INTERVAL - time.monotonic()))
                elapsed = time.monotonic() - started
            finally:
                if proc.poll() is None:
                    try:
                        os.killpg(proc.pid, signal.SIGKILL)
                    except ProcessLookupError:
                        pass
                    proc.wait()
            log.seek(0)
            output = log.read()
            if proc.returncode or marker not in output:
                raise SystemExit(f"GTK self-test did not complete successfully (exit {proc.returncode})")
            if fixture is not None:
                extra["committed_buffers"] = verify_binary(place, before, content, output, helper_samples)
            if not fusion and fixture is None:
                images = list(root.glob("BloodStudio-*/photo.png"))
                if len(images) != 1 or images[0].read_bytes()[16:24] != bytes.fromhex("0000078000000438"):
                    raise SystemExit("Missing desktop thumbnail export")
            if render and not any(p.stat().st_size for p in root.glob("Fusion-*/studio_orbit.mp4")):
                raise SystemExit("Missing MP4 from the GTK render test")
        if len(times) < 2 or not peak_pss or not peak_rss:
            raise SystemExit("Insufficient RSS/PSS samples. Check Linux procfs permissions.")
        gaps = sorted((b - a) * 1000 for a, b in zip(times, times[1:]))
        return {
            "self_test_passed": True,
            **extra,
            "scripted_wall_seconds": round(elapsed, 4),
            "peak_rss_kib": peak_rss,
            "peak_pss_kib": peak_pss,
            "samples": len(times),
            "median_gap_ms": round(statistics.median(gaps), 3),
            "p95_gap_ms": round(gaps[math.ceil(0.95 * len(gaps)) - 1], 3),
            "max_gap_ms": round(gaps[-1], 3),
            "max_sampled_processes": max_processes,
            "luau_helper_samples": helper_samples,
        }


def binary_trace(pivots, links):
    if pivots and links:
        raise SystemExit("Measure one binary trace at a time")
    if links:
        return ("Links.rbxm", binary_input(True),
                "Open model, frame both ends, follow both links, frame one end, close dock")
    if pivots:
        return ("Pivot.rbxm", binary_input(),
                "Open synthetic model, follow PrimaryPart, focus five attachments, close dock")
    return None


def measure(args):
    if platform.system() != "Linux" or not (PROC / "self/smaps_rollup").is_file():
        raise SystemExit("This tool requires Linux procfs with smaps_rollup")
    if args.runs < 1:
        raise SystemExit("Provide a positive number of runs")
    wrapper = args.display_wrapper.resolve(strict=True) if args.display_wrapper else None
    fixture = binary_trace(args.pivots, args.links)
    workload = "BloodStudio GTK --fusion-test" if args.fusion else "BloodStudio GTK --self-test"
    details = {}
    if fixture is not None:
        name, content, trace = fixture
        workload = f"BloodStudio GTK --self-test-binary {name}"
        details = {"fixture_sha256": hashlib.sha256(content).hexdigest(),
                   "fixture_bytes": len(content), "display_sha256": digest(wrapper),
                   "trace": trace}
    executable = digest(EDITOR)
    helper = digest(HELPER) if HELPER.is_file() else None
    names = ["bloodstudio", "sculta-blood"] if args.fusion else []
    if not args.fusion and fixture is None:
        names.append("bloodstudio-photo")
        details["trace"] = "Desktop controls, Blood Photo PNG, scene edit, Play, avatar and local duo"
    if args.render:
        names.append("bloodstudio-shot")
    tools = {name: digest(BUILD / name) for name in names}
    results = []
    for _ in range(args.runs):
        results.append(run(wrapper, args.fusion, args.render, fixture))
        if fixture is not None and digest(wrapper) != details["display_sha256"]:
            raise SystemExit("The display wrapper changed during measurement")
        if any(digest(BUILD / name) != checksum for name, checksum in tools.items()):
            raise SystemExit("A tool changed during measurement")
        if digest(EDITOR) != executable or (digest(HELPER) if HELPER.is_file() else None) != helper:
            raise SystemExit("The executable or helper changed during measurement")
    return {
        "schema": 1,
        "workload": workload,
        **details,
        **({"tools_sha256": tools, "render_mp4": args.render} if names else {}),
        "platform": "Linux",
        "architecture": platform.machine(),
        "editor_sha256": executable,
        "luau_helper_sha256": helper,
        "display_wrapper": wrapper is not None,
        "requested_renderer": "cairo",
        "target_interval_ms": INTERVAL * 1000,
        "method": [
            "Each run starts a fresh process with a private home, configuration and cache.",
            "Samples sum Linux smaps_rollup RSS and PSS across the editor and its live descendants.",
            "Each peak is the maximum sampled tree sum for that metric. The display wrapper and sampler are excluded.",
            "RSS counts shared pages for every process. PSS apportions them among users of those pages.",
            "Samples are sequential. Short-lived processes, including the Luau helper, and brief peaks can be missed.",
            "The sampler adds overhead. GPU allocations and external services are outside the measurement.",
            "Wall time includes display setup, programmed waits, screenshots, polling and shutdown. It is not editor latency.",
            "This is a scripted synthetic desktop test. It does not measure concurrent AI agents or comparative speed.",
        ],
        "runs": results,
        "median_peak_rss_kib": statistics.median(r["peak_rss_kib"] for r in results),
        "median_peak_pss_kib": statistics.median(r["peak_pss_kib"] for r in results),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--display-wrapper", type=Path, help="optional executable that launches the editor")
    parser.add_argument("--runs", type=int, default=3)
    binary = parser.add_mutually_exclusive_group()
    binary.add_argument("--links", action="store_true", help="measure read-only Links.rbxm on test-display")
    binary.add_argument("--pivots", action="store_true", help="measure read-only Pivot.rbxm on test-display")
    parser.add_argument("--fusion", action="store_true", help="exercise Sculta, Blood to Luau, Play and film export")
    parser.add_argument("--render", action="store_true", help="include a real local Bloodshot MP4 in --fusion")
    parser.add_argument("--output", type=Path, help="new private JSON file, default stdout")
    args = parser.parse_args()
    if (args.links or args.pivots) and (args.fusion or args.render or not args.display_wrapper):
        parser.error("Binary traces require --display-wrapper and exclude --fusion and --render")
    if args.render and not args.fusion:
        parser.error("--render requires --fusion")
    if args.output and args.output.exists():
        raise SystemExit("Choose an unused output filename")
    data = json.dumps(measure(args), indent=2, allow_nan=False) + "\n"
    if args.output:
        fd = os.open(args.output, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
        with os.fdopen(fd, "w", encoding="utf-8") as file:
            file.write(data)
    else:
        print(data, end="")


if __name__ == "__main__":
    try:
        main()
    except OSError as error:
        raise SystemExit(f"Measurement failed ({error.strerror})")
