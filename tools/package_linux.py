#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package a tested Linux build with corresponding sources and compiler notices."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
NAME = 'BloodStudio-Linux-x86_64.zip'
MEDIA = {'docs/media/BloodStudio.mp4', 'docs/media/preview.gif', 'docs/media/editor.mp4'}
NOTICES = ('LICENSE', 'THIRD-PARTY-NOTICES.md', 'UNICODE-LICENSE.txt')
DESKTOP_SOURCES = {
    'BloodPhoto.desktop', 'tests/test_photo.py', 'docs/PHOTO.md',
    'studio/photo/resize.blood', 'studio/photo/effects.blood', 'studio/photo/tests.blood',
    'studio/native/photo.h', 'tools/build_photo.py', 'studio/photo/png_io.c',
    'studio/photo/package.blood.in', 'studio/photo/main.blood', 'tests/photo.test.mjs',
    'studio/native/constraint_links.blood', 'tests/test_binary_links.py',
    'tests/test_binary_endpoints.py', 'tests/test_native_luau.py', 'tests/studio/validate_r15.server.luau',
    'studio/native/wardrobe_api.c', 'studio/native/wardrobe_api.h', 'studio/native/wardrobe.h',
    'studio/native/local_players.blood', 'studio/native/wardrobe.blood',
    'tests/test_wardrobe_api.py', 'tests/wardrobe_api_mock.c',
    'studio/native/model_pivots.blood', 'studio/native/model_pivots_tests.blood',
    'tests/test_binary_pivots.py', 'tests/test_binary_primary.py', 'tests/test_binary_measure.py',
    'studio/native/attachment_frames.blood', 'studio/native/attachment_frames_tests.blood',
    'studio/native/attachment_axes.h', 'tests/test_attachment_axes.py',
    'tests/attachment_axes_test.c', 'tests/test_binary_attachments.py',
    'studio/native/avatar.blood', 'studio/native/character.luau', 'studio/native/workspace.luau',
    'studio/native/objects_tests.blood', 'studio/scene/objects_tests.blood',
    'studio/import_scene/objects_tests.blood', 'tests/test_roblox_objects.py',
    'bridge/generate.py', 'bridge/voxel.py', 'sculta/LICENSE', 'sculta/src/main.blood',
    'sculta/package.blood', 'tools/build_sculta.py', 'studio/scene/sculta.blood',
    'studio/native/sculta.c', 'studio/native/sculta_import.blood', 'studio/native/gameplay.blood',
    'studio/native/languages/blood-gameplay.lang', 'studio/native/gameplay.h', 'studio/native/fusion_test.h', 'studio/transpile/translate.blood',
    'studio/native/shot.blood', 'studio/native/render_shot.h', 'film/shot/renderer-source.sh',
    'examples/quai.sculta', 'examples/balise.sculta', 'examples/damage.blood', 'examples/naval.blood',
    'studio/native/preview.blood', 'studio/native/preview_tests.blood',
    'studio/native/camera_input.h', 'tests/test_binary_wheel.py',
    'tests/test_binary_camera.py', 'tests/camera_reference.rs',
    'studio/native/binary_motion.h', 'tests/test_binary_motion.py',
    'studio/native/binary_faces.h', 'studio/native/binary_exercise.h',
    'studio/native/depth_clip.h', 'studio/native/binary_paint.h', 'studio/native/binary_tree.h',
    'tests/test_binary_tree.py', 'tests/test_binary_range.py', 'tests/binary_range_test.c',
    'tests/test_binary_copy.py', 'tests/binary_copy_test.c',
    'tests/test_binary_depth.py', 'tests/test_binary_preview.py', 'tests/test_binary_faces.py', 'tests/binary_paint_test.c',
    'studio/native/account.c', 'studio/native/account.h', 'studio/native/launcher.c',
    'tests/test_account_flow.py', 'tests/account_flow_mock.c',
    'tests/test_launcher.py', 'tests/test_account_ui.py', 'tests/account_ui_mock.c',
    *(f'studio/native/account_{part}.{ext}' for part in ('request', 'callback', 'transport') for ext in ('h', 'c')),
    *(f'tests/{name}' for part in ('request', 'callback', 'transport')
      for name in (f'test_account_{part}.py', f'account_{part}_mock.c')),
    'studio/native/agents.c', 'tests/test_native_agents.py', 'studio/native/menus.blood',
    'agents/compare.mjs', 'studio/native/missions.blood', 'studio/native/missions.h',
    'studio/native/ribbon.blood', 'studio/native/chrome.h', 'agents/bloodstudio.mjs',
    'studio/native/publish.c', 'studio/native/binary.c', 'studio/native/binary.blood',
    'studio/inspect/hierarchy.blood', 'studio/inspect/LICENSE-rbx_binary.txt',
    'studio/native/tabler.h', 'studio/native/LICENSE-Tabler',
    'tools/build_native.py', 'tools/build_luau.py', 'tools/tabler.py',
    'tests/test_publish.py', 'tests/publish_mock.c',
}
# The prebuilt editor links to system libraries, which are not distributed here.
# Reject a stale binary built before the publishing or source editor bindings.
DESKTOP_LIBRARIES = ('libgtk-4', 'libgtksourceview-5', 'libcurl', 'libjansson', 'libsoup-3.0')


def check_desktop(files):
    missing = DESKTOP_SOURCES.difference(files)
    if missing:
        raise SystemExit('Missing tracked desktop sources or notices: ' + ', '.join(sorted(missing)))
    binary = ROOT / 'build/BloodStudio'
    dynamic = subprocess.check_output(['readelf', '-d', binary], env={'LC_ALL': 'C'}, text=True)
    needed = re.findall(r'\(NEEDED\).*?\[([^\]]+)\]', dynamic)
    for library in DESKTOP_LIBRARIES:
        if not any(name.startswith(library + '.so') for name in needed):
            raise SystemExit(f'Missing {library} dependency in build/BloodStudio. Rebuild the desktop.')


def package(notices, dest):
    files = subprocess.check_output(['git', 'ls-files', '-z'], cwd=ROOT).decode().split('\0')
    files = [p for p in files if p and not p.startswith('downloads/') and p not in MEDIA]
    check_desktop(files)
    files += ['build/bloodstudio', 'build/Comparatif.html', 'build/BloodStudio', 'build/bloodstudio-view', 'build/bloodstudio-vfx', 'build/styles', 'build/bloodstudio-ux', 'build/bloodstudio-anim', 'build/bloodstudio-model', 'build/studio',
              'build/bloodstudio-luau', 'build/luau-source.zip', 'build/sculta-blood', 'build/bloodstudio-photo', 'build/bloodstudio-audio']
    # The commands that have their own program: the list is the one that builds them.
    words = re.search(r'set -- ([a-z ]+)', (ROOT / 'tools/build-tools.sh').read_text()).group(1).split()
    files += ['build/bloodstudio-' + word for word in words]
    for path in files:
        source = ROOT / path
        if not source.is_file() or source.is_symlink() or source.resolve() != source:
            raise SystemExit(f'Expected a regular package file: {path}')
    dest.mkdir(parents=True, exist_ok=True)
    target = dest / NAME

    def put(z, path, source):
        data = source.read_bytes()
        if path == 'README.md':
            data = data.replace(b'src="docs/media/preview.gif"',
                b'src="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/preview.gif"')
        info = ZipInfo('BloodStudio/' + path, date_time=(2026, 12, 30, 0, 0, 0))
        info.create_system = 3
        info.external_attr = (0o100755 if source.stat().st_mode & 0o111 else 0o100644) << 16
        z.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)

    with ZipFile(target, 'w') as archive:
        for path in sorted(files):
            put(archive, path, ROOT / path)
        for name in NOTICES:
            put(archive, 'licenses/Blood/' + name, notices / name)
    checksum = hashlib.sha256(target.read_bytes()).hexdigest()
    (dest / 'SHA256SUMS').write_text(f'{checksum}  {NAME}\n')
    print(f'{target} · {target.stat().st_size} bytes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('notices', type=Path, help='Directory of the pinned Blood release')
    parser.add_argument('--dest', type=Path, default=ROOT / 'build' / 'dist')
    args = parser.parse_args()
    package(args.notices, args.dest)
