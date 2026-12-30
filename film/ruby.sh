#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/film
node film/data.mjs >build/film/data.hpp
g++ -std=c++17 -O3 -Ibuild/film film/ruby.cc -o build/film/ruby $(pkg-config --cflags --libs pangocairo cairo)
if [[ "${1:-}" = stills ]]; then
  cd build/film
  for t in 8.5 13.2 17 20.5 23.8 25.9 28 32 38 43 48 51.2 54; do ./ruby "$t" "ruby-$t.png"; done
  exit
fi
if [[ "${1:-}" != reuse-intro ]]; then
  g++ -O3 -std=c++17 -fopenmp film/intro.cc -o build/film/intro
  build/film/intro | ffmpeg -y -loglevel error -f rawvideo -pix_fmt bgra -s 1280x720 -r 24 -i - \
    -c:v libx264 -pix_fmt yuv420p -crf 12 -preset veryfast -threads 4 build/film/intro.mkv
fi
node film/score.mjs build/film/score.wav
cd build/film
out=../../docs/media
./ruby | ffmpeg -y -loglevel error -f rawvideo -pix_fmt bgra -s 1280x720 -r 24 -i - \
  -c:v libx264 -crf 13 -pix_fmt yuv420p -preset veryfast -threads 4 type.mkv
# The intro is six seconds. Reprise the opening motif and keep the final cadence.
ffmpeg -y -loglevel error -i intro.mkv -i type.mkv -i score.wav -filter_complex \
  "[0:v]setsar=1,fade=in:d=0.25,fade=out:st=5.8:d=0.2[a];[1:v]setsar=1[b];[a][b]concat=n=2:v=1:a=0,scale=1920:1080:flags=lanczos[v];[2:a]asplit=2[s][t];[s]atrim=0:20.5,asetpts=PTS-STARTPTS[lead];[lead][t]acrossfade=d=0.5:c1=tri:c2=tri[m]" \
  -map '[v]' -map '[m]' -c:v libx264 -crf 25 -x264-params zones=0,143,q=29 -pix_fmt yuv420p -preset fast -threads 5 -movflags +faststart -c:a aac -b:a 160k \
  -metadata title="BloodStudio — Three AI agents. One Roblox game." "$out/BloodStudio.mp4"
ffmpeg -y -loglevel error -i "$out/BloodStudio.mp4" -filter_complex \
  "[0:v]trim=start=1.5:end=8.5,setpts=PTS-STARTPTS,fps=8,scale=560:315:flags=lanczos,split[a][b];[a]palettegen=stats_mode=diff:max_colors=112[p];[b][p]paletteuse=dither=bayer:bayer_scale=5:diff_mode=rectangle" -loop 0 "$out/preview.gif"
