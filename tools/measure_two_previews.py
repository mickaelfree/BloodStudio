# SPDX-License-Identifier: GPL-3.0-only
"""Start two real GTK processes on different test displays. Linux, local sample only."""

import argparse
import hashlib
import json
import re
import statistics
import subprocess
import sys
import tempfile
import time
from contextlib import ExitStack
from pathlib import Path


def digest(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()


def measure(root, files, studio):
    from measure_native import matches, sample, tree

    binary = studio / "build/BloodStudio"
    before = [digest(p) for p in files]
    with ExitStack() as stack:
        jobs = []
        for i, file in enumerate(files):
            d = root / str(i)
            d.mkdir()
            env = {
                "PATH": "/usr/bin:/bin",
                "HOME": str(d),
                "LANG": "C.UTF-8",
                "GSK_RENDERER": "cairo",
                "GTK_THEME": "Adwaita:dark",
                "GSETTINGS_BACKEND": "memory",
                "GTK_A11Y": "none",
                "OFFSCREEN_DEBUG": "1",
                "XDG_RUNTIME_DIR": str(d),
            }
            d.chmod(0o700)
            for k in ("CACHE", "CONFIG", "DATA", "STATE"):
                env["XDG_" + k + "_HOME"] = str(d / k)
            proc = stack.enter_context(
                subprocess.Popen(
                    [studio / "build/test-display", binary, "--capture", d, file],
                    cwd=d,
                    env=env,
                    stdout=subprocess.PIPE,
                    stderr=subprocess.STDOUT,
                )
            )
            jobs.append(proc)
        try:
            t0 = time.monotonic()
            logs = []
            while any(p.poll() is None for p in jobs):
                if time.monotonic() - t0 > 20:
                    raise RuntimeError("GTK timeout")
                ids = [
                    int(p.name)
                    for job in jobs
                    for p in tree(job.pid)
                    if matches(p, binary)
                ]
                if len(set(ids)) == 2:
                    rows = [sample(i) for i in ids]
                    if all(q[1] > 0 for q in rows):
                        logs.append(
                            (
                                time.monotonic(),
                                sum(q[0] for q in rows),
                                sum(q[1] for q in rows),
                            )
                        )
                time.sleep(0.005)
            if len(logs) < 4:
                raise RuntimeError("No simultaneous samples")
            captures = []
            for i, job in enumerate(jobs):
                log = job.communicate()[0].decode()
                if job.returncode or not re.search(
                    r"Shm buffers committed: [1-9]", log
                ):
                    raise RuntimeError("GTK trace failed")
                screens = list((root / str(i)).glob("BloodStudio-*/editor.png"))
                if len(screens) != 1 or screens[0].stat().st_size <= 10000:
                    raise RuntimeError("Missing or incomplete capture")
                captures.append(digest(screens[0]))
            if captures[0] == captures[1] or [digest(p) for p in files] != before:
                raise RuntimeError("Indistinguishable captures or modified input")
            return {
                "observed_overlap_ms": round((logs[-1][0] - logs[0][0]) * 1000, 1),
                "samples": len(logs),
                "peak_rss_mib": round(max(q[1] for q in logs) / 1024, 2),
                "peak_pss_mib": round(max(q[2] for q in logs) / 1024, 2),
            }
        finally:
            for proc in jobs:
                if proc.poll() is None:
                    proc.kill()


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--studio", type=Path, required=True)
    p.add_argument(
        "--variants",
        type=Path,
        required=True,
        help="Directory containing two local binary files",
    )
    p.add_argument(
        "--names",
        nargs=2,
        default=["Brise-Lame-Assaut.rbxl", "Brise-Lame-Tempete.rbxl"],
        help="Two distinct synthetic RBXL basenames",
    )
    args = p.parse_args()
    studio = args.studio.resolve()
    sys.path.insert(0, str(studio / "tools"))
    if any(Path(n).name != n or not n.endswith(".rbxl") for n in args.names):
        p.error("Provide two .rbxl file names, without paths")
    files = [(args.variants / n).resolve(strict=True) for n in args.names]
    if files[0].samefile(files[1]) or any(
        not f.is_file() or f.stat().st_size > 8 * 1024 * 1024 for f in files
    ):
        p.error("Expected two distinct regular files up to 8 MiB each")
    results = []
    for i in range(4):
        with tempfile.TemporaryDirectory() as d:
            results.append(measure(Path(d), files, studio))
    print(
        json.dumps(
            {
                "platform": "Linux",
                "workload": "Two concurrent native BloodStudio GTK read-only binary previews on two test Wayland displays",
                "method": "Each run uses two fresh homes, two processes and their descendants, and checks distinct outputs and unchanged input. Warmup excluded. Peak combined smaps_rollup sampled while both windows are running. Shared pages double-counted in RSS. Excludes harnesses, AI, MCP, games in Play and GPU. Short peaks may be missed.",
                "editor": digest(studio / "build/BloodStudio"),
                "inputs": [digest(p) for p in files],
                "warmup": results[0],
                "runs": results[1:],
                "median": {
                    k: statistics.median(r[k] for r in results[1:])
                    for k in ("peak_rss_mib", "peak_pss_mib")
                },
            },
            indent=2,
        )
    )
