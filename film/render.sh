#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/film
if [[ "${1:-}" = lettering ]]; then
  (cd film/lettering && blood build --release lettering.main --opt 3 -o "$PWD/../../build/lettering")
  build/lettering > docs/media/wordmark.svg
  exit
fi
rsvg-convert -w 2900 -o build/film/word.png docs/media/wordmark.svg
node film/data.mjs > build/film/data.hpp
g++ -O3 -std=c++17 -Ibuild/film film/press.cc -o build/film/press $(pkg-config --cflags --libs pangocairo cairo)
cd build/film
if [[ "${1:-}" = stills ]]; then
  for t in 2 5 9 14 16.7 19 23 27 31 35; do ./press still "$t" "shot-$t.png"; done
  exit
fi
node ../../film/score.mjs score.wav
out=../../docs/media
./press main | ffmpeg -y -loglevel error -f rawvideo -pixel_format bgra -video_size 1920x1080 -framerate 30 -i - -i score.wav \
  -c:v libx264 -preset fast -crf 19 -threads 5 -movflags +faststart -pix_fmt yuv420p -c:a aac -b:a 192k \
  -metadata title="BloodStudio — Three AI agents. One Roblox project." "$out/BloodStudio.mp4"
./press loop | ffmpeg -y -loglevel error -f rawvideo -pixel_format bgra -video_size 800x450 -framerate 10 -i - \
  -filter_complex "[0:v]split[a][b];[a]palettegen=stats_mode=full:max_colors=128[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" -loop 0 "$out/preview.gif"
