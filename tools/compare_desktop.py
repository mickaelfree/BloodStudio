#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare two 1360×781 desktop screenshots. Report RGB differences only.

The fixed reference layout covers every pixel exactly once. Coordinates use
half-open boxes [left, top, right, bottom]. No registration, resampling, masks,
image contents, source paths or embedded metadata enter the report. Equal RGB
triples count as identical pixels. MAE averages absolute channel differences
over all pixels and all three channels on the 0–255 scale. This measures a
particular rendered frame, not feature parity or performance.
"""
import argparse
import json
from pathlib import Path
import sys
import warnings

from PIL import Image, ImageChops

SIZE = (1360, 781)
BOXES = {
    "menu": (0, 0, 1360, 33),
    "test_bar": (0, 33, 1360, 66),
    "ribbon": (0, 66, 1360, 125),
    "toolbox": (0, 125, 273, 757),
    "viewport": (273, 125, 1100, 607),
    "output": (273, 607, 1100, 757),
    "explorer": (1100, 125, 1360, 416),
    "properties": (1100, 416, 1360, 757),
    "status": (0, 757, 1360, 781),
}


def read_rgb(path):
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        with Image.open(path, formats=["PNG"]) as image:
            if image.size != SIZE or image.n_frames != 1 or image.mode not in ("RGB", "RGBA"):
                raise ValueError("Expected a single 1360×781 RGB or RGBA PNG")
            return image.convert("RGB")


def metrics(diff):
    pixels = diff.width * diff.height
    red, green, blue = diff.split()
    # A pixel is unchanged only when every channel has zero error.
    matches = ImageChops.lighter(ImageChops.lighter(red, green), blue).histogram()[0]
    total = sum((index % 256) * count for index, count in enumerate(diff.histogram()))
    return {
        "pixels": pixels,
        "identical_pixels": matches,
        "identical_pct": round(100 * matches / pixels, 8),
        "mae_rgb": round(total / (3 * pixels), 8),
    }


def compare(reference, capture):
    diff = ImageChops.difference(read_rgb(reference), read_rgb(capture))
    return {
        "width": SIZE[0],
        "height": SIZE[1],
        "global": metrics(diff),
        "regions": {name: {"box_xyxy_exclusive": list(box), **metrics(diff.crop(box))}
                    for name, box in BOXES.items()},
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--output", type=Path, help="new report file (defaults to stdout)")
    args = parser.parse_args()
    try:
        report = json.dumps(compare(args.reference, args.capture), indent=2) + "\n"
    except (OSError, ValueError, SyntaxError, Warning, Image.DecompressionBombError):
        print("Expected two readable, single-frame 1360×781 RGB or RGBA PNGs.", file=sys.stderr)
        return 2
    if args.output is None:
        sys.stdout.write(report)
    else:
        try:
            with args.output.open("x", encoding="utf-8") as dest:
                dest.write(report)
        except OSError:
            print("Cannot create report. Choose a new writable output file.", file=sys.stderr)
            return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
