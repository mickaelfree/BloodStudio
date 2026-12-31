#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Host CLI for the optional headless Blender mesh path.

    python3 tools/mesh_pipeline.py blender --in mesh.obj --out mesh.fbx
    python3 tools/mesh_pipeline.py blender-status

Uses system Python only. Looks up Blender on PATH and honours the BLENDER
environment variable. Missing Blender is a skip (exit 0), never a crash.
"""
from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = Path(__file__).resolve().parent / "blender_roblox.py"
MAX_INPUT_BYTES = 32 * 1024 * 1024
TIMEOUT_SEC = 120
INPUT_EXTS = {".obj", ".glb", ".gltf", ".fbx", ".stl"}
OUTPUT_EXTS = {".fbx", ".obj"}


def emit(payload, code=0):
    sys.stdout.write(json.dumps(payload, separators=(",", ":")) + "\n")
    sys.stdout.flush()
    return code


def find_blender():
    env = os.environ.get("BLENDER", "").strip()
    if env:
        candidate = Path(env)
        if candidate.is_file() and os.access(candidate, os.X_OK):
            return str(candidate)
        found = shutil.which(env)
        if found:
            return found
    return shutil.which("blender")


def last_json_line(text):
    for line in reversed(text.splitlines()):
        line = line.strip()
        if line.startswith("{") and line.endswith("}"):
            try:
                return json.loads(line)
            except json.JSONDecodeError:
                continue
    return None


def blender_status():
    path = find_blender()
    payload = {
        "ok": True,
        "available": bool(path),
        "blender": path,
    }
    if path:
        try:
            proc = subprocess.run(
                [path, "--version"],
                capture_output=True,
                text=True,
                timeout=30,
                check=False,
            )
            first = (proc.stdout or proc.stderr or "").splitlines()
            if first:
                payload["version"] = first[0].strip()
        except (OSError, subprocess.TimeoutExpired):
            payload["available"] = False
            payload["blender"] = path
            payload["reason"] = "blender failed to report a version"
    else:
        payload["reason"] = "blender not installed"
    return emit(payload, 0)


def run_blender(args):
    blender = find_blender()
    if not blender:
        return emit(
            {"ok": True, "skipped": True, "reason": "blender not installed"},
            0,
        )

    src = Path(args.src)
    dst = Path(args.dst)
    if not src.is_file():
        return emit({"ok": False, "error": f"input missing: {src}"}, 1)
    if src.suffix.lower() not in INPUT_EXTS:
        return emit({"ok": False, "error": f"unsupported input format: {src.suffix}"}, 1)
    if dst.suffix.lower() not in OUTPUT_EXTS:
        return emit({"ok": False, "error": f"unsupported output format: {dst.suffix}"}, 1)
    try:
        size = src.stat().st_size
    except OSError as exc:
        return emit({"ok": False, "error": str(exc)}, 1)
    if size > MAX_INPUT_BYTES:
        return emit(
            {
                "ok": False,
                "error": f"input exceeds {MAX_INPUT_BYTES} bytes",
            },
            1,
        )
    if dst.exists() and not args.force:
        return emit(
            {"ok": False, "error": f"refusing to overwrite existing output: {dst}"},
            1,
        )
    if not SCRIPT.is_file():
        return emit({"ok": False, "error": f"missing Blender script: {SCRIPT}"}, 1)

    cmd = [
        blender,
        "-b",
        "--python-exit-code",
        "1",
        "--python",
        str(SCRIPT),
        "--",
        "--in",
        str(src),
        "--out",
        str(dst),
    ]
    if args.decimate is not None:
        cmd.extend(["--decimate", str(args.decimate)])
    if args.tris is not None:
        cmd.extend(["--tris", str(args.tris)])
    if args.cleanup:
        cmd.append("--cleanup")

    try:
        proc = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            timeout=TIMEOUT_SEC,
            check=False,
            cwd=str(ROOT),
        )
    except subprocess.TimeoutExpired:
        return emit({"ok": False, "error": f"blender timed out after {TIMEOUT_SEC}s"}, 1)
    except OSError as exc:
        return emit({"ok": False, "error": str(exc)}, 1)

    if proc.stderr:
        sys.stderr.write(proc.stderr)
        if not proc.stderr.endswith("\n"):
            sys.stderr.write("\n")
    report = last_json_line(proc.stdout or "")
    if report is None:
        err = (proc.stderr or proc.stdout or "blender produced no JSON summary").strip()
        return emit({"ok": False, "error": err.splitlines()[-1] if err else "blender failed"}, 1)
    code = 0 if report.get("ok") and proc.returncode == 0 else 1
    if not report.get("ok"):
        code = 1
    return emit(report, code)


def build_parser():
    parser = argparse.ArgumentParser(prog="mesh_pipeline")
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("blender-status", help="report whether Blender is available")
    blender = sub.add_parser("blender", help="cleanup, decimate, and export via Blender")
    blender.add_argument("--in", dest="src", required=True)
    blender.add_argument("--out", dest="dst", required=True)
    blender.add_argument("--decimate", type=float, default=None)
    blender.add_argument("--tris", type=int, default=None)
    blender.add_argument("--cleanup", action="store_true")
    blender.add_argument("--force", action="store_true")
    return parser


def main(argv=None):
    parser = build_parser()
    try:
        args = parser.parse_args(argv)
    except SystemExit as exc:
        code = exc.code if isinstance(exc.code, int) else 1
        if code == 0:
            return 0
        return emit({"ok": False, "error": "invalid arguments"}, 2)
    if args.command == "blender-status":
        return blender_status()
    if args.command == "blender":
        if args.decimate is not None and not (0.0 < args.decimate <= 1.0):
            return emit({"ok": False, "error": "--decimate must be in (0, 1]"}, 1)
        if args.tris is not None and args.tris < 1:
            return emit({"ok": False, "error": "--tris must be a positive integer"}, 1)
        return run_blender(args)
    return emit({"ok": False, "error": "unknown command"}, 2)


if __name__ == "__main__":
    raise SystemExit(main())
