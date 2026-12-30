#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build a standalone Blood image worker. Only PNG and font I/O use C."""
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"


def flags(option):
    return subprocess.check_output(
        ["pkg-config", option, "libpng", "pangocairo"], text=True).split()


def main():
    BUILD.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="photo-") as tmp:
        folder = Path(tmp)
        src = folder / "photo"
        shutil.copytree(ROOT / "studio/photo", src)
        (folder / "workspace.blood").write_text(
            'Workspace { members: ["photo"], toolchain: "0.0.26" }\n')
        template = (src / "package.blood.in").read_text()
        includes = flags("--cflags-only-I")
        libs = [s.removeprefix("-l") for s in flags("--libs-only-l")] + ["z"]
        (src / "package.blood").write_text(
            template.replace("@INCLUDES@", json.dumps(includes))
                    .replace("@LIBS@", json.dumps(libs)))
        exe = folder / "bloodstudio-photo"
        for args in (["check"], ["lint"], ["test", "photo", "--engine", "native", "--release"],
                     ["build", "--release", "photo.main", "--opt", "3", "-o", str(exe)]):
            subprocess.run(["blood", *args], cwd=folder, check=True)
        exe.replace(BUILD / exe.name)


if __name__ == "__main__":
    main()
