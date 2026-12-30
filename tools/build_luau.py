#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the optional Linux Luau helper from Rustudio's pinned MIT sources."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import os
from pathlib import Path
import platform
import subprocess
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
MODULES = ("Common", "Ast", "Compiler", "Bytecode", "VM")
FLAGS = ("-O2", "-DNDEBUG", "-std=c++17", "-ffile-prefix-map=.=.",
         *(f"-Iluau/{module}/include" for module in MODULES))
# rustudio-org/rustudio a00f0eb849499ad604bdab700d1cd259e004e2df
# Hash sorted path, NUL and raw SHA-256 for each of the 130 distributed files.
PIN = "0cfdc37b7a52c399287f676961fee86ebb4f137813395a478eada3ac5bf1eb6f"


def upstream(root):
    """Take a single verified snapshot used for both compilation and distribution."""
    if root.is_symlink() or (root / "luau").is_symlink():
        raise SystemExit("Expected regular luau0-src and luau directories")
    paths = [root / "LICENSE", root / "PATCHES.md"]
    for module in MODULES:
        folder = root / "luau" / module
        if folder.is_symlink() or not folder.is_dir():
            raise SystemExit(f"Invalid source directory for {module}")
        for path in folder.rglob("*"):
            if path.is_symlink():
                raise SystemExit("Symlinks are not allowed in Luau sources")
            if not path.is_dir():
                if path.suffix not in (".h", ".cpp"):
                    raise SystemExit(f"Unexpected file in {module}")
                paths.append(path)
    files = {}
    check = sha256()
    for path in sorted(paths, key=lambda p: p.relative_to(root).as_posix()):
        if path.is_symlink() or not path.is_file():
            raise SystemExit("Expected regular files in the Luau snapshot")
        name = path.relative_to(root).as_posix()
        files[name] = path.read_bytes()
        check.update(name.encode() + b"\0" + sha256(files[name]).digest())
    if check.hexdigest() != PIN:
        raise SystemExit("Luau source mismatch. Use vendor/luau0-src at Rustudio a00f0eb8.")
    return files


def archive(files, output):
    with ZipFile(output, "w") as bundle:
        for name, data in files.items():
            info = ZipInfo(f"luau0-src/{name}")
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            bundle.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)


def build(root, objects_only):
    files = upstream(root)
    compiler = subprocess.check_output(["g++", "--version"])
    target = subprocess.check_output(["g++", "-dumpmachine"])
    if platform.system() != "Linux" or not target.startswith(b"x86_64") or b"linux" not in target:
        raise SystemExit("The Luau helper currently targets Linux x86_64")
    # Include the complete snapshot hash, hence every source and header.
    key = sha256(b"\0".join([compiler, target, PIN.encode(), *map(os.fsencode, FLAGS)])).hexdigest()
    cache = BUILD / "luau-objects" / key
    cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="luau-work-") as temp:
        dest = Path(temp)
        for name, data in files.items():
            path = dest / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        # Pass only relative file names to GCC, with the temporary root mapped
        # as well so __FILE__ and diagnostics in the helper stay portable.
        flags = [*FLAGS, f"-ffile-prefix-map={dest}=."]

        def compile_one(name):
            obj = cache / (name.replace("/", "-") + ".o")
            if not obj.is_file() or obj.is_symlink():
                part = dest / obj.name
                subprocess.run(["g++", *flags, "-c", name, "-o", part.name], cwd=dest, check=True)
                part.replace(obj)
            return obj

        sources = [name for name in files if name.endswith(".cpp")]
        with ThreadPoolExecutor(max_workers=4) as pool:
            objects = list(pool.map(compile_one, sources))
        if not objects_only:
            helper = ROOT / "studio/native/luau.cpp"
            if helper.is_symlink() or not helper.is_file():
                raise SystemExit("Missing studio/native/luau.cpp")
            (dest / "luau.cpp").write_bytes(helper.read_bytes())
            binary = dest / "bloodstudio-luau"
            subprocess.run(["g++", *flags, "luau.cpp", *objects, "-s", "-o", binary.name],
                           cwd=dest, check=True)
            content = binary.read_bytes()
            if any(os.fsencode(p) in content for p in (ROOT, root.resolve())):
                raise SystemExit("Refusing to publish an executable containing a local source path")
        bundle = dest / "luau-source.zip"
        archive(files, bundle)
        bundle.replace(BUILD / bundle.name)
        if not objects_only:
            binary.replace(BUILD / binary.name)
            print("Built build/bloodstudio-luau")
        print(f"Verified {len(files)} source files, {len(objects)} objects and build/luau-source.zip")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="path to Rustudio vendor/luau0-src")
    parser.add_argument("--objects-only", action="store_true", help="prepare upstream dependencies only")
    args = parser.parse_args()
    try:
        build(args.source, args.objects_only)
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error))
