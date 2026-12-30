#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Reproduce the Blood Photo walkthrough from synthetic GTK and Fusion test folders."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def run(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('desktop', type=Path, help='synthetic check_desktop.py --keep output folder')
    parser.add_argument('fusion', type=Path, help='synthetic test-fusion output folder with MP4')
    parser.add_argument('output', type=Path, help='new local MP4 path')
    args = parser.parse_args()
    if args.output.suffix.lower() != '.mp4' or args.output.exists() or args.output.is_symlink():
        parser.error('Choose an unused .mp4 filename')
    report = json.loads((ROOT / 'results/atelier-photo.json').read_text())
    movie = (args.fusion / 'studio_orbit.mp4').resolve(strict=True)
    panel = (args.desktop / 'photo-panel.png').resolve(strict=True)
    ffmpeg = ['ffmpeg', '-nostdin', '-hide_banner', '-loglevel', 'error', '-n']
    cli = ['node', ROOT / 'agents/bloodstudio.mjs']
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        project = root / 'Sky'
        project.mkdir()
        (project / 'demo.project.json').write_text('{"tree":{}}')
        source = root / 'frame.png'
        run(*ffmpeg, '-ss', '1.6', '-i', movie, '-frames:v', '1', '-threads', '1', source)
        if hashlib.sha256(source.read_bytes()).hexdigest() != report['input_sha256']:
            print('Different input pixels or encoding. Check that the source is the synthetic Sky Islands orbit.')
        images = []
        for workspace in ('soleil', 'nuit', 'impact'):
            record = next(r for r in report['renders'] if r['copy'] == workspace and r['recipe']['output'] == 'v3')
            recipe = record['recipe']
            copy = json.loads(run(*cli, 'fork', workspace, '--project', project, capture_output=True).stdout)
            target = Path(copy['root']) / 'build/photos'
            (target / 'frame.png').write_bytes(source.read_bytes())
            controls = [arg for key, value in recipe.items() if key not in ('output', 'source', 'preview')
                        for arg in ('--' + key, str(value))]
            metadata = json.loads(run(*cli, 'photo', 'frame', 'v3', '--project', project, '--workspace',
                                      workspace, *controls, capture_output=True).stdout)
            if (metadata['width'], metadata['height']) != (record['width'], record['height']):
                raise ValueError('Unexpected export dimensions')
            print(workspace, metadata['sha256'], 'matches recorded output:', metadata['sha256'] == record['sha256'])
            images.append(target / 'v3.png')
        frames = [(movie, '01   /   BLOODSHOT     +     SKY ISLANDS'),
                  (panel, '02   /   PLUGINS     +     BLOOD PHOTO'),
                  (images[0], '03   /   MCP     +     THUMBNAIL A'),
                  (images[1], '04   /   MCP     +     THUMBNAIL B'),
                  (images[2], '05   /   MCP     +     ICON     512 x 512')]
        sources, filters = [], []
        for i, (filename, label) in enumerate(frames):
            if i:
                sources.extend(['-loop', '1', '-framerate', '24', '-t', '4' if i == 1 else '3'])
            sources.extend(['-i', filename])
            filters.append(f'[{i}:v]fps=24,scale=1200:612:force_original_aspect_ratio=decrease:'
                           'flags=lanczos,pad=1280:720:(ow-iw)/2:82+(612-ih)/2:color=0x15161a,setsar=1,'
                           "drawbox=x=40:y=31:w=8:h=27:color=0xfb475c:t=fill,"
                           f"drawtext=font=Sans:fontsize=22:fontcolor=white:x=65:y=34:text='{label}',"
                           f'format=yuv420p,setpts=PTS-STARTPTS[v{i}]')
        graph = ';'.join(filters) + ';[v0][v1][v2][v3][v4]concat=n=5:v=1:a=0[v]'
        run(*ffmpeg, *sources, '-filter_complex', graph, '-map', '[v]', '-an', '-map_metadata', '-1',
            '-c:v', 'libx264', '-threads', '4', '-crf', '17', '-movflags', '+faststart', args.output)


if __name__ == '__main__':
    main()
