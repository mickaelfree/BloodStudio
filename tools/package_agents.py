#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package the portable Node sources after package_linux.py and refresh SHA256SUMS."""
import argparse
import hashlib
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
NAME = 'BloodStudio-Agents.zip'
LINUX = 'BloodStudio-Linux-x86_64.zip'

# Never recurse into project directories. They can contain local copies,
# workspace registries, build results and user-created scripts.
FILES = (
    'BloodStudio-Agents.cmd', 'BloodStudio-Agents.command', 'BloodStudio-Agents.desktop',
    'LICENSE', 'NOTICE.md', 'agents/export-xml.js',
    'agents/README.md', 'agents/bloodstudio.mjs', 'agents/index.html',
    'agents/interface.css', 'agents/interface.js', 'agents/protocol.mjs',
    'agents/ui.mjs', 'agents/workspace.mjs', 'agents/compare.mjs', 'agents/mesh.mjs',
    'agents/art.mjs',
    'docs/AGENTS.md', 'docs/media/bloodstudio.png', 'docs/media/wordmark.svg',
    'examples/JumpLab/.gitignore', 'examples/JumpLab/JumpLab.project.json',
    'examples/JumpLab/Jump.server.luau', 'examples/JumpLab/TrailGuide.client.luau',
    'examples/JumpLab/Victory.server.luau', 'examples/JumpLab/README.md',
    'examples/JumpLab/rokit.toml',
)
# Set modes explicitly, including on hosts whose checkouts lack Unix mode bits.
EXECUTABLES = {'BloodStudio-Agents.command', 'BloodStudio-Agents.desktop', 'agents/bloodstudio.mjs'}


def package(dest):
    dest.mkdir(parents=True, exist_ok=True)
    target = dest / NAME
    with TemporaryDirectory(dir=dest) as tmp:
        staged = Path(tmp) / NAME
        with ZipFile(staged, 'w') as archive:
            for name in sorted(FILES):
                source = ROOT / name
                if source.resolve() != source or not source.is_file() or source.stat().st_nlink != 1:
                    raise ValueError(f'Expected an unlinked regular source file at {name}')
                info = ZipInfo('BloodStudio-Agents/' + name, date_time=(2026, 12, 30, 0, 0, 0))
                info.create_system = 3
                info.external_attr = (0o100755 if name in EXECUTABLES else 0o100644) << 16
                archive.writestr(info, source.read_bytes(), compress_type=ZIP_DEFLATED, compresslevel=9)

        archives = [staged]
        page = dest / 'BloodStudio.html'
        if page.is_file() and not page.is_symlink():
            archives.append(page)
        linux = dest / LINUX
        if linux.is_symlink():
            raise ValueError(f'Refusing linked archive {LINUX}')
        if linux.is_file():
            archives.append(linux)
        checksums = Path(tmp) / 'SHA256SUMS'
        checksums.write_bytes(''.join(
            f'{hashlib.sha256(file.read_bytes()).hexdigest()}  {file.name}\n'
            for file in archives
        ).encode('ascii'))
        staged.replace(target)
        checksums.replace(dest / checksums.name)
    print(f'{target} · {target.stat().st_size} bytes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dest', type=Path, default=ROOT / 'downloads')
    package(parser.parse_args().dest)
