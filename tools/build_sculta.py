#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test and compile the standalone Blood geometry processor with no FFI."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
SOURCE = ROOT / "sculta"


def main():
    BUILD.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="sculta-") as private:
        binary = Path(private) / "sculta-blood"
        for args in (["check"], ["lint"], ["test", "--engine", "native", "--release"],
                     ["build", "--release", "--opt", "3", "-o", str(binary)]):
            subprocess.run(["blood", *args], cwd=SOURCE, check=True)
        if os.fsencode(ROOT) in binary.read_bytes():
            raise SystemExit("Local source path in executable")
        subprocess.run([binary, "--version"], check=True)
        binary.replace(BUILD / binary.name)


if __name__ == "__main__":
    try:
        main()
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error))
