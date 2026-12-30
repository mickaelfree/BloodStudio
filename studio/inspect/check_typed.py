#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test typed RBXL columns on generated input. No game script is executed.

Run without options for the Python oracle. Add --blood to compare the
optimized Blood reader and --rustudio PATH for offline import and export.
"""
from argparse import ArgumentParser
from itertools import permutations, product
import json
import os
from pathlib import Path
import re
import struct
import subprocess
from tempfile import TemporaryDirectory

from check_hierarchy import build, expected

SOURCE = '-- Épreuve de lecture\nprint("Harbor")\n'.encode()
OPAQUE = b"\xfe\xff\x00\x81\x00"
LOCK_FAULTS = ("lock-empty", "lock-short", "lock-long", "lock-tag", "lock-value", "lock-duplicate")
TRANSPARENCY_FAULTS = (
    "alpha-empty", "alpha-short", "alpha-long", "alpha-tag", "alpha-duplicate",
    "alpha-nan", "alpha-inf", "alpha-minus-inf",
)


def u32(value):
    return struct.pack("<I", value)


def string(data):
    if isinstance(data, str):
        data = data.encode()
    return u32(len(data)) + data


def chunk(tag, data):
    return tag + u32(0) + u32(len(data)) + u32(0) + data


def planes(words):
    return b"".join(map(bytes, zip(*(word.to_bytes(4, "big") for word in words))))


def refs(values):
    deltas = [v - p for p, v in zip([0] + values, values)]
    return planes([(d << 1) ^ (d >> 31) for d in deltas])


def vectors(*rows):
    def rotated(value):
        bits, = struct.unpack("<I", struct.pack("<f", value))
        return ((bits << 1) & 0xffffffff) | (bits >> 31)
    return b"".join(planes(map(rotated, axis)) for axis in zip(*rows))


def fixture(fault=None, *, transparency=(0.25, 0.625), locked=(1, 0), foreign=False, crossing=False):
    """Two sibling Parts in reverse PRNT order and one server script."""
    classes = [
        ("Workspace", [1], ["Workspace"], True),
        ("Folder", [4], ["Harbor"], False),
        ("Part", [11, 22], ["Deck", "Beacon"], False),
        ("ServerScriptService", [31], ["ServerScriptService"], True),
        ("Script", [33], ["Main"], False),
    ]
    blocks = [struct.pack("<14sHIIQ", b"<roblox!\x89\xff\r\n\x1a\n", 0, len(classes), 6, 0)]
    for key, (name, ids, _, service) in enumerate(classes):
        body = u32(key) + string(name) + bytes([service]) + u32(len(ids)) + refs(ids)
        blocks.append(chunk(b"INST", body + (b"\x01" if service else b"")))

    def prop(key, name, data):
        blocks.append(chunk(b"PROP", u32(key) + string(name) + data))

    for key, (_, _, names, _) in enumerate(classes):
        prop(key, "Name", b"\x01" + b"".join(map(string, names)))
    prop(2, "Anchored", b"\x02\x01\x00")
    prop(2, "CanCollide", b"\x02\x00" + bytes([2 if fault == "bool" else 1]))
    if locked is not None:
        lock = b"\x02" + bytes(locked)
        prop(2, "Locked", {"lock-empty": b"", "lock-short": lock[:-1],
                           "lock-long": lock + b"\0", "lock-tag": b"\x01" + lock[1:],
                           "lock-value": lock[:-1] + b"\x02"}.get(fault, lock))
        if fault == "lock-duplicate":
            prop(2, "Locked", lock)
    # Red, green and blue planes for Deck then Beacon (opposite of Explorer).
    rgb = bytes([0x1a, 13, 240, 105, 86, 172, 91])
    prop(2, "Color3uint8", {"rgb-short": rgb[:-1], "rgb-long": rgb + b"\0",
                            "rgb-tag": b"\x0c" + rgb[1:]}.get(fault, rgb))
    if fault == "rgb-duplicate":
        prop(2, "Color3uint8", rgb)
    if transparency is not None:
        deck, beacon = transparency
        beacon = {"alpha-nan": float("nan"), "alpha-inf": float("inf"),
                  "alpha-minus-inf": -float("inf")}.get(fault, beacon)
        alpha = b"\x04" + vectors((deck,), (beacon,))
        prop(2, "Transparency", {"alpha-empty": b"", "alpha-short": alpha[:-1],
                                 "alpha-long": alpha + b"\0",
                                 "alpha-tag": b"\x03" + alpha[1:]}.get(fault, alpha))
        if fault == "alpha-duplicate":
            prop(2, "Transparency", alpha)
    if foreign:
        # A same-named property outside BasePart is not necessarily a Float32.
        prop(1, "Transparency", OPAQUE)
        prop(1, "Locked", OPAQUE)
    sizes = b"\x0e" + vectors((12, 1, 8), (2, 5, 1.5))
    if crossing:
        sizes = b"\x0e" + vectors((8, 6, 0.5), (8, 6, 0.5))
    prop(2, "size", sizes[:-1] if fault == "short" else sizes)
    if fault == "duplicate":
        prop(2, "Size", sizes)
    # Rotation 2 is identity. The second matrix is a quarter turn about Y.
    matrix = struct.pack("<9f", 0, 0, 1, 0, 1, 0, -1, 0, 0)
    frames = bytes([16, 1 if fault == "rotation" else 2, 0]) + matrix
    if crossing:
        # Deck and Beacon intersect at their centers. Their front faces
        # exchange depth across the vertical middle of the viewport.
        frames = b"\x10" + b"".join(
            b"\x00" + struct.pack("<9f", 0.8, 0, s, 0, 1, 0, -s, 0, 0.8)
            for s in (-0.6, 0.6))
        prop(2, "CFrame", frames + vectors((0, 0, 0), (0, 0, 0)))
    else:
        prop(2, "CFrame", frames + vectors((0, 0, 0), (4, 3, float("nan") if fault == "nan" else 0)))
    prop(2, "UnknownPreviewData", OPAQUE)
    prop(4, "Source", b"\x01" + string(b"\xff" if fault == "utf8" else SOURCE))
    order = [1, 4, 22, 11, 31, 33]
    blocks.append(chunk(b"PRNT", b"\x00" + u32(len(order)) + refs(order) + refs([-1, 1, 4, 4, -1, 31])))
    blocks.append(chunk(b"END\x00", b"</roblox>"))
    return b"".join(blocks)


def rotation_fixture():
    # Build every proper signed permutation independently of the compact ID
    # formula. Rustudio can then re-encode these full matrices as axis codes.
    records = []
    for order in permutations(range(3)):
        inversions = sum(order[i] > order[j] for i in range(3) for j in range(i + 1, 3))
        for signs in product([-1, 1], repeat=3):
            if (-1)**inversions * signs[0] * signs[1] * signs[2] == 1:
                values = [signs[i] if order[i] == j else 0 for i in range(3) for j in range(3)]
                records.append(b"\0" + struct.pack("<9f", *values))
    if len(set(records)) != 24:
        raise AssertionError("Expected 24 distinct rotations")
    ids = list(range(3, 27))
    classes = [("Workspace", [1]), ("Model", [2]), ("Part", ids)]
    blocks = [struct.pack("<14sHIIQ", b"<roblox!\x89\xff\r\n\x1a\n", 0, 3, 26, 0)]
    for key, (name, group) in enumerate(classes):
        body = u32(key) + string(name) + bytes([key == 0]) + u32(len(group)) + refs(group)
        blocks.append(chunk(b"INST", body + (b"\1" if key == 0 else b"")))
    blocks.append(chunk(b"PROP", u32(1) + string("Name") + b"\1" + string("Rotations")))
    names = b"".join(string(f"Frame{i}") for i in ids)
    blocks.append(chunk(b"PROP", u32(2) + string("Name") + b"\1" + names))
    positions = vectors(*[(i, -i - 0.5, 2 * i) for i in ids])
    blocks.append(chunk(b"PROP", u32(2) + string("CFrame") + b"\x10" + b"".join(records) + positions))
    blocks.append(chunk(b"PRNT", b"\0" + u32(26) + refs([1, 2] + ids) + refs([-1, 1] + [2]*24)))
    return b"".join(blocks) + chunk(b"END\0", b"</roblox>")


def frames(rows):
    return {r["name"]: r["cframe"] for r in rows if r["class_name"] == "Part"}


def check_fixture(rows):
    if [(r["name"], r["referent"], r["parent"]) for r in rows] != [
            ("Workspace", 1, -1), ("Harbor", 4, 1), ("Beacon", 22, 4), ("Deck", 11, 4),
            ("ServerScriptService", 31, -1), ("Main", 33, 31)]:
        raise AssertionError("Unexpected parent or sibling order")
    beacon, deck = rows[2:4]
    if [r["rgb"] for r in rows] != [-1, -1, 0xf0565b, 0x0d69ac, -1, -1]:
        raise AssertionError("Unexpected Color3uint8 planes or referent mapping")
    if [r["transparency"] for r in rows] != [None, None, 0.625, 0.25, None, None]:
        raise AssertionError("Unexpected Transparency values or referent mapping")
    if [r["locked"] for r in rows] != [-1, -1, 0, 1, -1, -1]:
        raise AssertionError("Unexpected Locked values or referent mapping")
    if (beacon["anchored"], beacon["can_collide"], deck["anchored"], deck["can_collide"]) != (0, 1, 1, 0):
        raise AssertionError("Mixed Boolean properties changed")
    if (beacon["size"] != dict(x=2, y=5, z=1.5) or deck["size"] != dict(x=12, y=1, z=8)
            or beacon["cframe"] != dict(position=dict(x=4, y=3, z=0), right=dict(x=0, y=0, z=-1),
                                        up=dict(x=0, y=1, z=0), back=dict(x=1, y=0, z=0))
            or deck["cframe"] != dict(position=dict(x=0, y=0, z=0), right=dict(x=1, y=0, z=0),
                                      up=dict(x=0, y=1, z=0), back=dict(x=0, y=0, z=1))):
        raise AssertionError("Unexpected position, dimensions or local axes")
    if [r["source"].encode() for r in rows if r["has_source"]] != [SOURCE]:
        raise AssertionError("Source did not survive the import")


def probe(program, path):
    return json.loads(subprocess.check_output([program, path], timeout=30))


def check_rustudio(binary, root, place, rows, program):
    # No Play, live game, credentials or user plugins. All paths are generated.
    env = {k: os.environ[k] for k in ("PATH", "LD_LIBRARY_PATH", "RUSTUDIO_API_DUMP") if k in os.environ}
    env.update(HOME=str(root), RUSTUDIO_OFFLINE="1", RUSTUDIO_NO_NETWORK="1",
               RUSTUDIO_NO_STUDIO_FETCH="1", RUSTUDIO_NO_UPDATE_CHECK="1",
               RUSTUDIO_DETERMINISTIC="1", RUSTUDIO_NO_AUTO_TELEMETRY="1")
    for kind in ("CACHE", "CONFIG", "DATA", "STATE"):
        path = root / kind.lower()
        path.mkdir()
        env[f"XDG_{kind}_HOME"] = str(path)

    def run(*options):
        result = subprocess.run([binary, *options, "--no-plugins", "--no-addons"], cwd=root,
                                env=env, check=True, timeout=60, capture_output=True, text=True)
        return result.stdout + "\n" + result.stderr

    stats = run("--stats", place)
    for name in {row["class_name"] for row in rows}:
        count = sum(r["class_name"] == name for r in rows)
        if re.findall(rf"(?m)^[ \t]*(\d+)[ \t]+{name}[ \t]*$", stats) != [str(count)]:
            raise AssertionError(f"Unexpected Rustudio class count for {name}")
    run("--dump-scripts", place, "dump")
    if (root / "dump/ServerScriptService.Main.luau").read_bytes() != SOURCE:
        raise AssertionError("Rustudio script bytes changed")
    print(f"Rustudio confirmed six instances across five classes and {len(SOURCE)} script bytes")
    if not program:
        return
    run("--export-project", "project", place, "--no-sourcemap",
        "--containers", "Workspace,ServerScriptService")
    exported = root / "project/src"
    if (exported / "ServerScriptService/Main.server.luau").read_bytes() != SOURCE:
        raise AssertionError("Unexpected script bytes in Rustudio project export")
    # Rustudio reassigns referents in each exported model. Match by path and
    # compare only the decoded subset, never infer lossless binary support.
    for original in rows[2:4]:
        model = exported / "Workspace/Harbor" / (original["name"] + ".rbxm")
        result, = probe(program, model)
        for key in ("class_name", "name", "anchored", "can_collide", "size", "cframe", "rgb",
                    "transparency", "locked"):
            # Export may elide the default false. Raw reads above remain strict.
            if key == "locked" and original[key] == 0 and result[key] == -1:
                continue
            if result[key] != original[key]:
                raise AssertionError(f"Rustudio export changed {model.name} {key}")
    print("Blood reread both Rustudio RBXM exports with matching transforms, sizes, colors, transparency and flags")

    rotations = root / "rotations.rbxl"
    run("--export-project", "rotation-project", rotations, "--no-sourcemap", "--containers", "Workspace")
    model = root / "rotation-project/src/Workspace/Rotations.rbxm"
    if frames(probe(program, model)) != frames(expected(rotation_fixture(), None)):
        raise AssertionError("Rustudio re-export changed the rotation set")
    print("Blood verified 24 rotations and signed positions after Rustudio model export")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--blood", action="store_true", help="build the optimized Blood reader")
    parser.add_argument("--rustudio", type=Path, help="check the generated file offline")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="bloodstudio-typed-") as directory:
        root = Path(directory)
        data = fixture()
        place = root / "Harbor.rbxl"
        place.write_bytes(data)
        rows = expected(data, None)
        check_fixture(rows)
        program = build(root) if args.blood else None
        if program and probe(program, place) != rows:
            raise AssertionError("Blood did not match the typed reference")
        rotations = root / "rotations.rbxl"
        rotations.write_bytes(rotation_fixture())
        matrices = expected(rotation_fixture(), None)
        if len(frames(matrices)) != 24 or (program and probe(program, rotations) != matrices):
            raise AssertionError("Unexpected explicit rotation set")
        # Keep absent distinct from zero. The decoder must preserve finite
        # out-of-range values even if the viewer clamps them for display.
        # Distinct mantissas exercise both low byte planes as well.
        mixed = (float.fromhex("0x1.00804p-2"), float.fromhex("0x1.48acd2p-1"))
        for values in (None, (0.0, 1.0), (-0.125, 1.125), mixed):
            variant = fixture(transparency=values, foreign=True)
            expected_rows = [dict(row, transparency=None) for row in rows]
            if values is not None:
                expected_rows[3]["transparency"], expected_rows[2]["transparency"] = values
            if expected(variant, None) != expected_rows:
                raise AssertionError(f"Reference changed Transparency {values}")
            if program:
                sample = root / "transparency.rbxl"
                sample.write_bytes(variant)
                if probe(program, sample) != expected_rows or sample.read_bytes() != variant:
                    raise AssertionError(f"Blood changed Transparency {values} or the input")
        for locks in (None, (0, 1), (0, 0), (1, 1)):
            variant = fixture(locked=locks, foreign=True)
            expected_rows = [dict(row, locked=-1) for row in rows]
            if locks is not None:
                expected_rows[3]["locked"], expected_rows[2]["locked"] = locks
            if expected(variant, None) != expected_rows:
                raise AssertionError(f"Reference changed Locked {locks}")
            if program:
                sample = root / "locks.rbxl"
                sample.write_bytes(variant)
                if probe(program, sample) != expected_rows or sample.read_bytes() != variant:
                    raise AssertionError(f"Blood changed Locked {locks} or the input")
        cases = ("short", "bool", "duplicate", "rotation", "nan", "utf8",
                 "rgb-short", "rgb-long", "rgb-tag", "rgb-duplicate", *TRANSPARENCY_FAULTS,
                 *LOCK_FAULTS)
        for fault in cases:
            bad = fixture(fault)
            try:
                expected(bad, None)
            except ValueError:
                pass
            else:
                raise AssertionError(f"Reference accepted {fault}")
            if program:
                malformed = root / "invalid.rbxl"
                malformed.write_bytes(bad)
                result = subprocess.run([program, malformed], timeout=30, capture_output=True)
                if (result.returncode != 1 or result.stdout
                        or not result.stderr.startswith(b"hierarchy: byte ")):
                    raise AssertionError(f"Blood did not cleanly reject {fault}")
        label = "Blood and Python" if program else "Python reference"
        print(f"{label} verified {len(rows)} typed nodes and rejected {len(cases)} malformed files")
        if args.rustudio:
            check_rustudio(args.rustudio.resolve(strict=True), root, place, rows, program)
        if place.read_bytes() != data or rotations.read_bytes() != rotation_fixture():
            raise AssertionError("The original binary input changed")


if __name__ == "__main__":
    main()
