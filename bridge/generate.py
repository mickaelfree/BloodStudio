"""Sculta-Pipe -> original GLB + preview + editable BloodStudio place.
SPDX-License-Identifier: GPL-3.0-only
"""

from __future__ import annotations

import argparse
import collections
import hashlib
import json
import math
import os
import re
import resource
import stat
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "bridge"))
from voxel import boxes

BIN = ROOT / "build"
SCULTA = BIN / "sculta-blood"
STUDIO = BIN / "bloodstudio"
MAX_SOURCE = 262144


def limits():
    # Bound code from the editor, including pathological procedural scenes.
    resource.setrlimit(resource.RLIMIT_CPU, (10, 11))
    resource.setrlimit(resource.RLIMIT_FSIZE, (64 * 1024**2, 64 * 1024**2))
    resource.setrlimit(resource.RLIMIT_AS, (1536 * 1024**2, 1536 * 1024**2))
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))


def call(argv, cwd, data=b""):
    child = subprocess.run(
        argv,
        check=False,
        cwd=cwd,
        input=data,
        capture_output=True,
        timeout=14,
        preexec_fn=limits,
        env={"LANG": "C.UTF-8", "PATH": "/usr/bin:/bin", "SCULTA_BLOOD_NATIVE_ONLY": "1"},
    )
    if child.returncode:
        reason = child.stderr.decode("utf-8", "replace").strip()
        try:
            reason = json.loads(child.stdout)["error"]
        except (ValueError, KeyError, TypeError):
            pass
        raise ValueError(
            reason[:800] or f"Calcul interrompu ({child.returncode}). Réduisez le modèle."
        )
    return child.stdout


def colors(path):
    # Read Sculta's material assignments, including shared meshes. Convert from
    # glTF linear colour to the RGB channels stored in Roblox Color3uint8.
    with path.open("rb") as f:
        magic, version, size, n, kind = struct.unpack("<4sIIII", f.read(20))
        if (
            magic != b"glTF"
            or version != 2
            or size != path.stat().st_size
            or kind != 0x4E4F534A
            or n > 16777216
        ):
            raise ValueError("En-tête glTF invalide.")
        js = json.loads(f.read(n))
    result = {}

    def channel(x):
        x = max(0.0, min(1.0, x))
        s = 12.92 * x if x <= 0.0031308 else 1.055 * (x ** (1 / 2.4)) - 0.055
        return min(255, int(s * 255 + 0.50001))

    for node in js["nodes"]:
        if "mesh" not in node:
            continue
        mesh = js["meshes"][node["mesh"]]
        prim = max(mesh["primitives"], key=lambda p: js["accessors"][p["indices"]]["count"])
        if "material" in prim:
            material = js["materials"][prim["material"]]
            rgb = material.get("pbrMetallicRoughness", {}).get("baseColorFactor", [1, 1, 1, 1])
            r, g, b = map(channel, rgb[:3])
            result[node.get("name", mesh.get("name", ""))] = (r << 16) | (g << 8) | b
    return result


def make_scene(items, palette, scale, offset):
    # Z-up, right-handed to Y-up, right-handed: +Y becomes -Z.
    commands = []
    used = set()
    counts = collections.Counter()
    for name, pos, size in sorted(items, key=lambda row: row[0] != "Spawn"):
        if not re.fullmatch(r"[A-Za-z0-9_.-]{1,128}", name):
            raise ValueError(f"Nom de pièce non pris en charge : {name[:90]}")
        x, y, z = pos
        w, d, h = size
        xyz = [n * scale + v for n, v in zip((x, z, -y), offset)]
        whd = [n * scale for n in (w, h, d)]
        if not all(math.isfinite(n) and abs(n) <= 1e6 for n in xyz) or not all(
            0.001 <= n <= 2048 for n in whd
        ):
            raise ValueError(
                f"{name} dépasse les dimensions acceptées. Ajustez l’échelle ou la résolution."
            )
        counts[name] += 1
        suffix = counts[name]
        title = name if suffix == 1 else f"{name}_{suffix}"
        while title in used:
            suffix += 1
            title = f"{name}_{suffix}"
        used.add(title)
        values = " ".join(format(n if n else 0, ".9g") for n in xyz + whd)
        commands.append(f"add {title} {values}")
        commands.append(f"paint {palette.get(name, 0xBFCBD6)}")
    if not commands:
        raise ValueError("Aucune pièce générée.")
    return ("\n".join(commands) + "\n").encode()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, nargs="?", help="Sculta-Pipe (défaut : stdin)")
    parser.add_argument("--out", required=True, type=Path, help="Répertoire vide ou à créer")
    parser.add_argument("--scale", type=float, default=1)
    parser.add_argument("--resolution", type=int, default=14)
    for axis in "xyz":
        parser.add_argument("--" + axis, type=float, default=0)
    args = parser.parse_args()
    if not 0 < args.scale <= 10000 or not all(
        math.isfinite(n) and abs(n) <= 1e6 for n in (args.x, args.y, args.z)
    ):
        raise ValueError("Échelle ou décalage hors limites.")
    if args.source:
        fd = os.open(args.source, os.O_RDONLY | os.O_NONBLOCK | os.O_NOFOLLOW)
        with os.fdopen(fd, "rb") as f:
            if not stat.S_ISREG(os.fstat(f.fileno()).st_mode):
                raise ValueError("Un fichier ordinaire est requis.")
            source = f.read(MAX_SOURCE + 1)
    else:
        source = sys.stdin.buffer.read(MAX_SOURCE + 1)
    if not source.strip() or len(source) > MAX_SOURCE or b"\x00" in source:
        raise ValueError("Source vide ou au-delà de 256 Kio.")
    source.decode("utf-8")
    dest = args.out.absolute()
    dest.mkdir(mode=0o700, parents=True, exist_ok=True)
    if dest.is_symlink() or any(dest.iterdir()):
        raise ValueError("Utilisez un dossier de sortie vide.")
    with tempfile.TemporaryDirectory(dir=dest, prefix=".sculta-") as td:
        tmp = Path(td)
        # Separate evaluation so native ScultaBlood handles compatible scripts.
        raw = call(
            [
                SCULTA,
                "eval",
                "--strict",
                "--no-fs",
                "--scene",
                "--json",
                "--out",
                "model.glb,model.obj",
            ],
            tmp,
            source,
        )
        evaluation = json.loads(raw)
        if not evaluation.get("ok"):
            raise ValueError("Géométrie non valide.")
        call(
            [
                SCULTA,
                "render",
                "--strict",
                "--no-fs",
                "--scene",
                "--size",
                "768",
                "--view",
                "iso",
                "--out",
                "preview.png",
            ],
            tmp,
            source,
        )
        items, approximated = boxes(tmp / "model.obj", resolution=args.resolution, max_parts=1300)
        palette = colors(tmp / "model.glb")
        commands = make_scene(items, palette, args.scale, (args.x, args.y, args.z))
        # Reopen through Blood's part-only reader. No script is accepted.
        xml = call([STUDIO, "--export", "-"], tmp, commands)
        (tmp / "scene.rbxlx").write_bytes(xml)
        if not xml or call([STUDIO, "--edit", "scene.rbxlx", "-"], tmp) != xml:
            raise ValueError("La relecture du modèle a modifié la scène.")
        check = "byte-identical"
        (tmp / "model.sculta").write_bytes(source)
        (tmp / "model.scene").write_bytes(commands)
        (tmp / "evaluation.json").write_bytes(raw)
        report = {
            "format": 1,
            "objects": len({x[0] for x in items}),
            "parts": len(items),
            "scale_studs_per_unit": args.scale,
            "offset": [args.x, args.y, args.z],
            "resolution": args.resolution,
            "approximated": sorted(approximated),
            "round_trip": check,
            "sha256": {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in tmp.iterdir()},
        }
        (tmp / "manifest.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n")
        # Link completed files without replacing any pre-existing output.
        for p in tmp.iterdir():
            os.link(p, dest / p.name)
    info = f"{len(items)} blocs · RBXLX vérifié"
    if approximated:
        info += (
            f" · {len(approximated)} forme(s) approchée(s) en blocs. Le GLB conserve le maillage."
        )
    else:
        info += " · Géométrie des blocs conservée."
    print(info)


if __name__ == "__main__":
    try:
        main()
    except (
        ValueError,
        OSError,
        IndexError,
        KeyError,
        struct.error,
        subprocess.SubprocessError,
    ) as exc:
        print(str(exc)[:820], file=sys.stderr)
        sys.exit(1)
