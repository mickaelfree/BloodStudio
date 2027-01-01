#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare the release Blood hierarchy to all four pinned Rojo fixtures.

The independent decoder requires Python 3 and system liblz4. With --rustudio,
also ask Rustudio Play for the three nested Folder paths. Only verified
fixture bytes enter Play, in an isolated offline session.
"""
from argparse import ArgumentParser
import ctypes
from ctypes.util import find_library
from hashlib import sha256
import json
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
from tempfile import TemporaryDirectory

from check_cli import FIXTURES, reference

PART_CLASSES = {
    "Part", "SpawnLocation", "MeshPart", "WedgePart", "CornerWedgePart", "TrussPart",
    "Seat", "VehicleSeat", "SkateboardPlatform", "UnionOperation", "NegateOperation",
    "IntersectOperation", "Terrain", "PartOperation", "BasePart",
}
ATTACHMENT_HOSTS = {
    "Beam", "Trail", "Constraint", "AlignOrientation", "AlignPosition", "AngularVelocity",
    "AnimationConstraint", "BallSocketConstraint", "HingeConstraint", "LineForce", "LinearVelocity",
    "PlaneConstraint", "Plane", "RigidConstraint", "RodConstraint", "RopeConstraint",
    "SlidingBallConstraint", "CylindricalConstraint", "PrismaticConstraint", "SpringConstraint",
    "Torque", "TorsionSpringConstraint", "UniversalConstraint", "VectorForce",
}
STUDIO = Path(__file__).resolve().parents[1]
NESTED = "models/three-nested-folders/binary.rbxm"
# The four pinned files whose digests are verified below contain five
# Color3uint8 values. Keep a direct check independent of node serialization.
PART_COLORS = {
    "places/baseplate-413/binary.rbxl": [("Baseplate", 0x635f62), ("Terrain", 0xa3a2a5)],
    "places/baseplate-566/binary.rbxl": [
        ("Baseplate", 0x5b5b5b), ("SpawnLocation", 0xa3a2a5), ("Terrain", 0xa3a2a5),
    ],
}

DRIVER = """namespace probe

pub fn main() -> u8 needs { std.sys.Stdio, std.sys.Env, std.sys.Fs } {
    let args = std.os.args()
    if args.len() != 1 { return 2 }
    try {
        let data = std.sys.Fs.read_regular_bounded(args[0], 268435456)?
        let nodes = inspect.hierarchy(data)?
        std.sys.Stdio.write_out(std.json.encode(nodes))?
        0
    } catch {
        inspect.Invalid { at, reason } => {
            std.sys.Stdio.eprintln("hierarchy: byte $at $reason")
            1
        },
        std.sys.IoError { .. } => 2,
    }
}
"""


def build(folder):
    # Compile a throwaway test entry without changing the shipped CLI.
    for module in ("inspect", "vendor/lz4"):
        source = STUDIO / module
        dest = folder / module
        dest.mkdir(parents=True)
        for file in source.glob("*.blood"):
            shutil.copyfile(file, dest / file.name)
    (folder / "workspace.blood").write_text(
        'Workspace { members: ["probe", "inspect", "vendor/lz4"], toolchain: "0.0.29" }\n')
    (folder / "probe").mkdir()
    (folder / "probe/package.blood").write_text(
        'Package { name: "probe", entry: "probe.main", caps: [.Stdio, .Env, .Fs], '
        'deps: [Dep { name: "inspect", caps: [.Stdio, .Fs] }] }\n')
    (folder / "probe/main.blood").write_text(DRIVER)
    program = folder / "test-hierarchy"
    subprocess.run(["blood", "build", "--release", "probe.main", "--opt", "3", "-o", program],
                   check=True, cwd=folder, timeout=180)
    return program


def column(data, offset, count):
    """Transpose the four byte planes, unzigzag and accumulate signed deltas."""
    planes = [data[offset + i * count:offset + (i + 1) * count] for i in range(4)]
    value = 0
    for octets in zip(*planes):
        encoded = int.from_bytes(bytes(octets), "big")
        value += (encoded >> 1) ^ -(encoded & 1)
        yield ctypes.c_int32(value).value


def text(data, start):
    size, = struct.unpack_from("<I", data, start)
    end = start + 4 + size
    return data[start + 4:end].decode("utf-8"), end


def xyz(values):
    if not all(map(math.isfinite, values)):
        raise ValueError("Non-finite geometry")
    return dict(zip("xyz", values, strict=True))


def rotation(code):
    # Roblox NormalId order: +X, +Y, +Z, -X, -Y, -Z.
    axes = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0), (0, -1, 0), (0, 0, -1)]
    a, b = divmod(code - 1, 6)
    if a not in range(6) or a % 3 == b % 3:
        raise ValueError("Unknown orientation")
    right, up = axes[a], axes[b]
    back = tuple(right[i] * up[j] - right[j] * up[i] for i, j in ((1, 2), (2, 0), (0, 1)))
    return right, up, back


def float_plane(raw, n):
    """The sign bit is rotated to bit zero before byte-plane interleaving."""
    if len(raw) != n * 4:
        raise ValueError("Unexpected float plane length")
    planes = [raw[i * n:(i + 1) * n] for i in range(4)]
    for octets in zip(*planes, strict=True):
        word = int.from_bytes(bytes(octets), "big")
        bits = ((word & 1) << 31) | (word >> 1)
        value, = struct.unpack(">f", bits.to_bytes(4, "big"))
        if not math.isfinite(value):
            raise ValueError("Non-finite float property")
        yield value


def geometry(name, raw, refs, instances):
    frame = {"CFrame": "cframe", "Transform": "bone_transform", "PivotOffset": "pivot_offset",
             "WorldPivotData": "world_pivot_data", "WorldPivot": "world_pivot"}.get(name)
    n = len(refs)
    present = None
    if name == "WorldPivotData" and raw[:1] == b"\x1e":
        # OptionalCFrame stores all frames first, then a tagged Bool vector.
        if len(raw) < 3 + 14*n or raw[-n-1] != 2:
            raise ValueError("Invalid OptionalCFrame payload")
        present = raw[len(raw)-n:]
        if any(value > 1 for value in present):
            raise ValueError("Invalid OptionalCFrame mask")
        raw = raw[1:-n-1]
    if not raw or raw[0] != (16 if frame else 14):
        raise ValueError("Unexpected geometry column")
    cursor = 1
    if frame:
        for ref in refs:
            if cursor >= len(raw):
                raise ValueError("Missing CFrame rotation")
            code = raw[cursor]
            cursor += 1
            if code:
                axes = rotation(code)
            else:
                # Rustudio crates/rustudio-core/src/math.rs, Xform::from_cframe.
                if cursor + 36 > len(raw):
                    raise ValueError("Incomplete CFrame matrix")
                matrix = struct.unpack_from("<9f", raw, cursor)
                cursor += 36
                axes = [matrix[i::3] for i in range(3)]
            right, up, back = map(xyz, axes)
            instances[ref][frame] = dict(right=right, up=up, back=back)

    if len(raw) != cursor + 12 * n:
        raise ValueError("Unexpected vector column length")
    vectors = []
    for _ in range(3):
        vectors.append(list(float_plane(raw[cursor:cursor + 4 * n], n)))
        cursor += n * 4
    for ref, vector in zip(refs, zip(*vectors), strict=True):
        if frame:
            instances[ref][frame]["position"] = xyz(vector)
        else:
            instances[ref]["size"] = xyz(vector)
    if present is not None:
        for ref, enabled in zip(refs, present, strict=True):
            if not enabled:
                instances[ref][frame] = None


def expected(data, lz4):
    # Only for the checksum-pinned files and local synthetic input.
    seen = set()
    classes, instances, children = {}, {}, {}
    for chunk in reference(data)["chunks"]:
        start = chunk["offset"] + 16
        raw = data[start:start + chunk["stored_bytes"]]
        if chunk["compression_hint"] == "lz4":
            size = chunk["uncompressed_bytes"]
            out = ctypes.create_string_buffer(size)
            if lz4(raw, out, len(raw), size) != size:
                raise AssertionError("Invalid fixture compression")
            raw = out.raw
        if chunk["name"] == "INST":
            key, = struct.unpack_from("<I", raw)
            name, pos = text(raw, 4)
            count, = struct.unpack_from("<I", raw, pos + 1)
            refs = list(column(raw, pos + 5, count))
            classes[key] = name, refs
            for ref in refs:
                instances[ref] = dict(referent=ref, class_name=name, name=name,
                                      source="", has_source=False, anchored=-1, can_collide=-1,
                                      size=None, cframe=None, bone_transform=None, rgb=-1, transparency=None, locked=-1,
                                      primary_part=None, pivot_offset=None, world_pivot_data=None, world_pivot=None,
                                      attachment0=None, attachment1=None)
        elif chunk["name"] == "PROP":
            key, = struct.unpack_from("<I", raw)
            name, pos = text(raw, 4)
            cls, refs = classes[key]
            part = cls in PART_CLASSES
            script = cls in {"Script", "LocalScript", "ModuleScript"}
            if not (name in {"Name", "CFrame"} or (name == "Source" and script)
                    or (cls in ATTACHMENT_HOSTS and name in {"Attachment0", "Attachment1"})
                    or (cls == "Bone" and name == "Transform")
                    or (cls in {"Model", "Actor", "Tool"} and name in {
                        "PrimaryPart", "WorldPivotData", "WorldPivot"})
                    or (part and name == "PivotOffset")
                    or (part and name in {"Anchored", "CanCollide", "Locked", "Size", "size",
                                          "Color3uint8", "Transparency"})):
                continue
            prop = key, "Size" if part and name == "size" else name
            if prop in seen:
                raise ValueError("Duplicate fixture property")
            seen.add(prop)
            if name in {"PrimaryPart", "Attachment0", "Attachment1"}:
                if len(raw) != pos + 1 + 4*len(refs) or raw[pos] != 0x13:
                    raise ValueError(f"Invalid {name} Ref column")
                # Endpoint columns preserve -1 and unresolved IDs for inspection.
                field = "primary_part" if name == "PrimaryPart" else name.lower()
                for ref, target in zip(refs, column(raw, pos + 1, len(refs)), strict=True):
                    instances[ref][field] = target
            elif name in {"Name", "Source"}:
                if raw[pos] != 1:
                    raise ValueError("Unexpected string type")
                pos += 1
                for ref in refs:
                    instances[ref][name.lower()], pos = text(raw, pos)
                    if name == "Source":
                        instances[ref]["has_source"] = True
                if pos != len(raw):
                    raise ValueError("Unexpected string column length")
            elif name == "Transparency":
                if raw[pos:pos + 1] != b"\x04":
                    raise ValueError("Unexpected Transparency type")
                for ref, value in zip(refs, float_plane(raw[pos + 1:], len(refs)), strict=True):
                    instances[ref]["transparency"] = value
            elif name == "Color3uint8":
                n = len(refs)
                if len(raw) != pos + 1 + 3 * n or raw[pos] != 0x1a:
                    raise ValueError("Unexpected Color3uint8 column")
                channels = struct.unpack_from(f"{n}s{n}s{n}s", raw, pos + 1)
                for ref, rgb in zip(refs, zip(*channels, strict=True), strict=True):
                    instances[ref]["rgb"] = int.from_bytes(bytes(rgb), "big")
            elif name in {"Anchored", "CanCollide", "Locked"}:
                if (len(raw) != pos + 1 + len(refs) or raw[pos] != 2
                        or any(value > 1 for value in raw[pos + 1:])):
                    raise ValueError("Unexpected Boolean column")
                field = "can_collide" if name == "CanCollide" else name.lower()
                for ref, value in zip(refs, raw[pos + 1:], strict=True):
                    instances[ref][field] = value
            else:
                geometry(name, raw[pos:], refs, instances)
        elif chunk["name"] == "PRNT":
            count, = struct.unpack_from("<I", raw, 1)
            subjects = column(raw, 5, count)
            parents = column(raw, 5 + count * 4, count)
            for ref, parent in zip(subjects, parents, strict=True):
                children.setdefault(parent, []).append(ref)

    for row in instances.values():
        if row["primary_part"] == -1 or row["primary_part"] not in instances:
            row["primary_part"] = None

    def visit(parent, depth):
        for ref in children.get(parent, []):
            yield dict(instances[ref], parent=parent, depth=depth)
            yield from visit(ref, depth + 1)

    rows = list(visit(-1, 0))
    if len(rows) != len(instances):
        raise AssertionError("Unexpected reference fixture hierarchy")
    return rows


def rustudio_check(rustudio, root, source, nodes):
    env = dict(os.environ, HOME=str(root), RUSTUDIO_OFFLINE="1",
               RUSTUDIO_DETERMINISTIC="1", RUSTUDIO_NO_AUTO_TELEMETRY="1")
    for kind in ("CACHE", "CONFIG", "DATA", "STATE"):
        path = root / kind.lower()
        path.mkdir()
        env[f"XDG_{kind}_HOME"] = str(path)
    (root / "paths.luau").write_text(
        'local paths = {}\n'
        'for _, obj in workspace:GetDescendants() do\n'
        '    if obj.ClassName == "Folder" then table.insert(paths, obj:GetFullName()) end\n'
        'end\n'
        'game:GetService("StudioTestService"):EndTest(paths)\n')
    result = root / "proof.json"
    subprocess.run([rustudio, source, "--no-render", "--no-ui", "--no-plugins", "--no-addons",
                    "--play", "--fixed-dt", "1/60", "--luau", "server", "paths.luau@0.5",
                    "--seconds", "2", "--result", result, "--fail-on-error"],
                   check=True, cwd=root, env=env, timeout=60)
    proof = json.loads(result.read_text())
    paths = {-1: "Workspace"}
    for node in nodes:
        paths[node["referent"]] = paths[node["parent"]] + "." + node["name"]
    if (proof["ended"] != "EndTest" or proof["errors"] or len(nodes) != 3
            or proof["end_test_value"] != list(paths.values())[1:]):
        raise AssertionError("Folder paths differ from Rustudio")
    print("Rustudio Play matched all three nested Folder paths")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("fixtures", type=Path)
    options = parser.add_mutually_exclusive_group()
    options.add_argument("--rustudio", type=Path, help="optional installed Rustudio executable")
    options.add_argument("--reference-only", action="store_true", help="inspect pinned inputs without Blood")
    args = parser.parse_args()
    library = find_library("lz4")
    if not library:
        raise SystemExit("Install liblz4 to run the reference decoder")
    lz4 = ctypes.CDLL(library).LZ4_decompress_safe
    lz4.argtypes = [ctypes.c_char_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
    lz4.restype = ctypes.c_int
    with TemporaryDirectory(prefix="bloodstudio-hierarchy-") as temp:
        root = Path(temp)
        program = None if args.reference_only else build(root)
        for name, digest in FIXTURES.items():
            data = (args.fixtures / name).read_bytes()
            if sha256(data).hexdigest() != digest:
                raise SystemExit("Unexpected Rojo fixture " + name)
            source = root / Path(name).name
            source.write_bytes(data)
            rows = expected(data, lz4)
            colors = sorted((r["name"], r["rgb"]) for r in rows if r["rgb"] != -1)
            if colors != PART_COLORS.get(name, []):
                raise AssertionError("Unexpected Color3uint8 values in " + name)
            if program:
                result = json.loads(subprocess.check_output([program, source], timeout=30))
                if rows != result:
                    raise AssertionError("Binary Explorer mismatch for " + name)
            mode = "matching" if program else "reference"
            print(f"{name}: {len(rows)} {mode} nodes, maximum depth {max(x['depth'] for x in rows)}, "
                  f"{sum(x['cframe'] is not None for x in rows)} CFrame, "
                  f"{sum(x['size'] is not None for x in rows)} sizes, "
                  f"{sum(x['rgb'] != -1 for x in rows)} colors, "
                  f"{sum(x['transparency'] is not None for x in rows)} transparencies, "
                  f"{sum(x['locked'] != -1 for x in rows)} lock flags, "
                  f"{sum(x['anchored'] != -1 and x['can_collide'] != -1 for x in rows)} flag pairs")
            if args.rustudio and name == NESTED:
                rustudio_check(args.rustudio.resolve(strict=True), root, source, rows)


if __name__ == "__main__":
    main()
