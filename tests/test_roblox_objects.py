# SPDX-License-Identifier: GPL-3.0-only
"""Test the typed XML witness, script embedding and the built CLI when present."""
import importlib.util
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from xml.etree import ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / "studio/native"
CLI = ROOT / "build/bloodstudio"


def module(path):
    spec = importlib.util.spec_from_file_location(Path(path).stem, ROOT / path)
    result = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(result)
    return result


witness = module("studio/import_scene/verify_document.py")
builder = module("tools/build_native.py")


def sample():
    root = ET.Element("roblox", version="4")
    world = ET.SubElement(root, "Item", {"class": "Workspace"})
    for kind, name, extra in [
        ("Part", "Seat", {}),
        ("SpawnLocation", "Start", {"Neutral": "true", "Enabled": "true"}),
        ("Seat", "Bench", {"Disabled": "false"}),
    ]:
        item = ET.SubElement(world, "Item", {"class": kind})
        props = ET.SubElement(item, "Properties")
        ET.SubElement(props, "string", name="Name").text = name
        for key, value in dict(Anchored="true", **extra).items():
            ET.SubElement(props, "bool", name=key).text = value
    server = ET.SubElement(root, "Item", {"class": "ServerScriptService"})
    script = ET.SubElement(server, "Item", {"class": "Script"})
    props = ET.SubElement(script, "Properties")
    ET.SubElement(props, "string", name="Name").text = "Main"
    ET.SubElement(props, "ProtectedString", name="Source").text = (
        (NATIVE / "character.luau").read_text() + '-- a < b & "c"\n'
    )
    return root


class RobloxObjects(unittest.TestCase):
    def test_count_classes_and_recover_exact_script(self):
        counts, source = witness.expected(ET.tostring(sample()))
        self.assertEqual(counts, dict(Workspace=1, Part=1, Seat=1, SpawnLocation=1,
                                      ServerScriptService=1, Script=1))
        self.assertEqual(source, (NATIVE / "character.luau").read_bytes() + b'-- a < b & "c"\n')

    def test_reject_unknown_nested_or_misconfigured_objects(self):
        root = sample()
        data = ET.tostring(root)
        for before, after in [
            (b'class="Seat"', b'class="VehicleSeat"'),
            (b'Neutral">true', b'Neutral">false'),
            (b'Enabled">true', b'Enabled">false'),
            (b'Disabled">false', b'Disabled">true'),
            (b'name="Enabled"', b'name="Neutral"'),
            (b'Anchored">true', b'Anchored">false'),
        ]:
            with self.subTest(change=before), self.assertRaises(ValueError):
                witness.expected(data.replace(before, after))
        world = root[0]
        seat = world[-1]
        world.remove(seat)
        world[0].append(seat)
        with self.assertRaises(ValueError):
            witness.expected(ET.tostring(root))

    def test_native_source_bundles_both_luau_programs_separately(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(builder, "flags", return_value="[]"):
            builder.prepare(Path(folder))
            bindings = (Path(folder) / "native/bindings.blood").read_text().splitlines()
        self.assertEqual(len(bindings), 3)
        for row, name, filename in [(bindings[1], "WORKSPACE", "workspace.luau"),
                                    (bindings[2], "NPC_SOURCE", "character.luau")]:
            prefix = f"priv const {name}: str = "
            self.assertTrue(row.startswith(prefix))
            self.assertEqual(json.loads(row[len(prefix):]), (NATIVE / filename).read_text())

    def test_command_log_reconstructs_by_class_including_sparse_ids(self):
        from desktop.editor import EditorError, reconstruct
        root = ET.parse(ROOT / "studio/scene/examples/platform.rbxlx")
        floor, pad, seat = root.findall("./Item/Item")
        floor.find("Properties/string").text = "Seat"
        pad.set("class", "SpawnLocation")
        seat.set("class", "Seat")
        seat.set("referent", "RBX4")
        commands = reconstruct(ET.tostring(root.getroot()))
        self.assertEqual([line.split()[0] for line in commands.splitlines()],
                         ["add", "spawn", "add", "delete", "seat"])
        seat.set("class", "VehicleSeat")
        with self.assertRaises(EditorError):
            reconstruct(ET.tostring(root.getroot()))

    @unittest.skipUnless(CLI.is_file(), "build the Blood CLI first")
    def test_typed_export_and_edit(self):
        def run(*options, lines=b"", ok=True):
            result = subprocess.run([CLI, *options, "-"], input=lines, capture_output=True, timeout=15)
            self.assertEqual(result.returncode == 0, ok, result.stderr)
            if not ok:
                self.assertEqual(result.stdout, b"")
            return result.stdout

        data = run("--export", lines=(b"add Seat 0 -1 0 20 2 20\n"
                                      b"spawn Start 0 0.25 0 6 0.5 6\n"
                                      b"seat Bench 5 0.5 0 2 1 2\n"))
        world = ET.fromstring(data).find("Item[@class='Workspace']")
        self.assertEqual([o.get("class") for o in world.findall("Item")],
                         ["Part", "SpawnLocation", "Seat"])
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "mixed.rbxlx"
            path.write_bytes(data)
            self.assertEqual(run("--edit", path), data)
            moved = run("--edit", path, lines=b"select 3\nmove 1 0 0\n")
            seat = ET.fromstring(moved).find(".//Item[@class='Seat']")
            self.assertEqual(float(seat.findtext("Properties/CoordinateFrame/X")), 6)
            self.assertEqual(path.read_bytes(), data)
            path.write_bytes(data.replace(b'Neutral">true', b'Neutral">false'))
            run("--edit", path, ok=False)
