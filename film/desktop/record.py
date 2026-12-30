#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Capture actual GTK frames with scripted input in an isolated editor build."""
import argparse
import os
from pathlib import Path
import shutil
import sys
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent

def run(root, sink, dest, keep):
    with tempfile.TemporaryDirectory(prefix="studio-take-") as work:
        base = Path(work)
        build = base / "build"
        (base / "tools").mkdir()
        shutil.copyfile(root / "tools/build_native.py", base / "tools/build_native.py")
        shutil.copytree(root / "studio", base / "studio", symlinks=True,
                        ignore=shutil.ignore_patterns(".blood*", "__pycache__"))
        harness = base / "studio/native/exercise.h"
        if any(p.is_symlink() for p in (harness, harness.parent)):
            raise ValueError("Expected regular editor sources")
        shutil.copyfile(HERE / "trace.h", harness)
        subprocess.run([sys.executable, "-B", "tools/build_native.py"], cwd=base, check=True)
        shutil.copy2(root / "build/bloodstudio-luau", build)
        frames = keep if keep else base / "frames"
        frames.mkdir(mode=0o700)
        env = dict(os.environ, GTK_THEME="Adwaita:dark", GTK_A11Y="none",
                   GSK_RENDERER="cairo", GSETTINGS_BACKEND="memory",
                   XDG_CONFIG_HOME=work, XDG_CACHE_HOME=work,
                   XDG_DATA_HOME=work)
        if sink:
            env["XDG_RUNTIME_DIR"] = work
        cmd = [build / "BloodStudio", "--self-test", frames]
        subprocess.run(([sink] if sink else []) + cmd, env=env, timeout=100, check=True)
        subprocess.run(["ffmpeg", "-v", "error", "-n", "-framerate", "24",
                        "-i", frames / "%04d.png", "-vf", "scale=1360:782:force_original_aspect_ratio=decrease:force_divisible_by=2,"
                        "pad=1360:782:(ow-iw)/2:(oh-ih)/2:color=0x191a1f,setsar=1",
                        "-an", "-c:v", "libx264", "-pix_fmt", "yuv420p", "-preset", "medium",
                        "-crf", "20", "-movflags", "+faststart", dest], check=True)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="BloodStudio tree containing build/bloodstudio-luau")
    parser.add_argument("output", type=Path, help="new MP4 file")
    parser.add_argument("--sink", type=Path, help="optional headless Wayland test runner")
    parser.add_argument("--frames", type=Path, help="new directory in which to retain source frames")
    args = parser.parse_args()
    run(args.root.resolve(), args.sink, args.output, args.frames.resolve() if args.frames else None)
