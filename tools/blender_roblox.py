#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Headless Blender cleanup, decimate, and Roblox FBX/OBJ export.

Run with:
    blender -b --python tools/blender_roblox.py -- --in mesh.obj --out mesh.fbx

Arguments after ``--``:
    --in PATH          input mesh (obj, glb, gltf, fbx, stl)
    --out PATH         output mesh (fbx or obj; format from extension)
    --decimate RATIO   optional collapse ratio in 0-1
    --tris N           optional target triangle count (Decimate collapse)
    --cleanup          merge by distance, recalc normals, triangulate n-gons,
                       remove loose geometry

Prints one JSON object on stdout. Missing input fails with
``{"ok":false,"error":"..."}`` and a non-zero exit.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

INPUT_EXTS = {".obj", ".glb", ".gltf", ".fbx", ".stl"}
OUTPUT_EXTS = {".fbx", ".obj"}
MERGE_DIST = 1e-4


def emit(payload, code=0):
    sys.stdout.write(json.dumps(payload, separators=(",", ":")) + "\n")
    sys.stdout.flush()
    raise SystemExit(code)


def fail(message, code=1):
    emit({"ok": False, "error": str(message)}, code)


def blender_argv(argv):
    if "--" in argv:
        return argv[argv.index("--") + 1 :]
    # Allow direct invocation for debugging; Blender always inserts "--".
    return argv[1:]


def parse_args(argv):
    parser = argparse.ArgumentParser(prog="blender_roblox", add_help=True)
    parser.add_argument("--in", dest="src", required=True)
    parser.add_argument("--out", dest="dst", required=True)
    parser.add_argument("--decimate", type=float, default=None)
    parser.add_argument("--tris", type=int, default=None)
    parser.add_argument("--cleanup", action="store_true")
    try:
        args = parser.parse_args(argv)
    except SystemExit as exc:
        if exc.code in (0, None):
            raise
        fail("invalid arguments")
    if args.decimate is not None and not (0.0 < args.decimate <= 1.0):
        fail("--decimate must be in (0, 1]")
    if args.tris is not None and args.tris < 1:
        fail("--tris must be a positive integer")
    return args


def mesh_objects():
    import bpy

    return [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]


def clear_scene():
    import bpy

    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for block in (bpy.data.meshes, bpy.data.materials, bpy.data.images, bpy.data.armatures):
        for item in list(block):
            block.remove(item)


def import_mesh(path: Path):
    import bpy

    ext = path.suffix.lower()
    filepath = str(path)
    if ext == ".obj":
        if hasattr(bpy.ops.wm, "obj_import"):
            bpy.ops.wm.obj_import(filepath=filepath)
        else:
            bpy.ops.import_scene.obj(filepath=filepath)
    elif ext == ".fbx":
        bpy.ops.import_scene.fbx(filepath=filepath)
    elif ext in {".glb", ".gltf"}:
        bpy.ops.import_scene.gltf(filepath=filepath)
    elif ext == ".stl":
        if hasattr(bpy.ops.wm, "stl_import"):
            bpy.ops.wm.stl_import(filepath=filepath)
        else:
            bpy.ops.import_mesh.stl(filepath=filepath)
    else:
        fail(f"unsupported input format: {ext}")
    if not mesh_objects():
        fail("import produced no mesh objects")


def select_only(obj):
    import bpy

    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def apply_and_freeze(obj):
    import bpy

    select_only(obj)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    obj.scale = (1.0, 1.0, 1.0)


def cleanup_mesh(obj):
    import bmesh

    mesh = obj.data
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=MERGE_DIST)
    loose_verts = [v for v in bm.verts if not v.link_faces]
    if loose_verts:
        bmesh.ops.delete(bm, geom=loose_verts, context="VERTS")
    loose_edges = [e for e in bm.edges if not e.link_faces]
    if loose_edges:
        bmesh.ops.delete(bm, geom=loose_edges, context="EDGES")
    if bm.faces:
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    ngons = [f for f in bm.faces if len(f.verts) > 4]
    if ngons:
        bmesh.ops.triangulate(bm, faces=ngons)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()


def triangle_count(obj):
    mesh = obj.data
    mesh.calc_loop_triangles()
    return len(mesh.loop_triangles)


def vertex_count(obj):
    return len(obj.data.vertices)


def apply_decimate(obj, ratio):
    import bpy

    ratio = max(0.0, min(1.0, float(ratio)))
    if ratio >= 0.999999:
        return
    select_only(obj)
    modifier = obj.modifiers.new(name="RobloxDecimate", type="DECIMATE")
    modifier.decimate_type = "COLLAPSE"
    modifier.ratio = ratio
    bpy.ops.object.modifier_apply(modifier=modifier.name)


def decimate_to_tris(obj, target):
    current = triangle_count(obj)
    if current <= target or current == 0:
        return
    apply_decimate(obj, target / current)


def prepare_meshes(cleanup, decimate, tris):
    objects = mesh_objects()
    for obj in objects:
        apply_and_freeze(obj)
        if cleanup:
            cleanup_mesh(obj)
        if decimate is not None:
            apply_decimate(obj, decimate)
        if tris is not None:
            decimate_to_tris(obj, tris)
        apply_and_freeze(obj)


def export_mesh(path: Path):
    import bpy

    path.parent.mkdir(parents=True, exist_ok=True)
    meshes = mesh_objects()
    bpy.ops.object.select_all(action="DESELECT")
    for obj in meshes:
        obj.select_set(True)
    if meshes:
        bpy.context.view_layer.objects.active = meshes[0]
    ext = path.suffix.lower()
    filepath = str(path)
    if ext == ".fbx":
        bpy.ops.export_scene.fbx(
            filepath=filepath,
            use_selection=True,
            object_types={"MESH"},
            use_mesh_modifiers=True,
            mesh_smooth_type="FACE",
            add_leaf_bones=False,
            bake_anim=False,
            apply_unit_scale=True,
            apply_scale_options="FBX_SCALE_ALL",
            axis_forward="-Z",
            axis_up="Y",
            path_mode="AUTO",
            embed_textures=False,
        )
    elif ext == ".obj":
        kwargs = dict(
            filepath=filepath,
            export_selected_objects=True,
            apply_modifiers=True,
            export_triangulated_mesh=True,
            export_materials=False,
            export_uv=True,
            export_normals=True,
            forward_axis="NEGATIVE_Z",
            up_axis="Y",
        )
        if hasattr(bpy.ops.wm, "obj_export"):
            bpy.ops.wm.obj_export(**kwargs)
        else:
            bpy.ops.export_scene.obj(
                filepath=filepath,
                use_selection=True,
                use_mesh_modifiers=True,
                use_triangles=True,
                use_materials=False,
                axis_forward="-Z",
                axis_up="Y",
            )
    else:
        fail(f"unsupported output format: {ext}")
    if not path.is_file():
        fail(f"export did not write {path}")


def summarize(path: Path):
    tris = sum(triangle_count(obj) for obj in mesh_objects())
    verts = sum(vertex_count(obj) for obj in mesh_objects())
    emit({"ok": True, "tris": tris, "verts": verts, "out": str(path)})


def main(argv=None):
    argv = blender_argv(sys.argv if argv is None else argv)
    args = parse_args(argv)
    src = Path(args.src)
    dst = Path(args.dst)
    if not src.is_file():
        fail(f"input missing: {src}")
    if src.suffix.lower() not in INPUT_EXTS:
        fail(f"unsupported input format: {src.suffix}")
    if dst.suffix.lower() not in OUTPUT_EXTS:
        fail(f"unsupported output format: {dst.suffix}")
    try:
        import bpy  # noqa: F401
    except ImportError:
        fail("this script must run inside Blender")
    try:
        clear_scene()
        import_mesh(src)
        prepare_meshes(args.cleanup, args.decimate, args.tris)
        export_mesh(dst)
        summarize(dst)
    except SystemExit:
        raise
    except Exception as exc:
        fail(str(exc))


if __name__ == "__main__":
    main()
