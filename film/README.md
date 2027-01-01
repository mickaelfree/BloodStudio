# Three AI agents. One Roblox game.

[Watch the film](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4) · [French subtitles](../docs/media/BloodStudio.fr.srt) · [Benchmark](../results/AGENTS.md)

The 56-second film opens with an original animated robot in a mechanical bay. A title over rippling water leads into Jump Lab. It shows an illustrated level, how to connect an agent, three edits, measured completion times and a separate scripted benchmark. The edits appear in sequence for readability. The agents actually worked in parallel. The illustrations are motion graphics. Test gameplay in Roblox Studio.

## Edit and build

Run from the root of the source checkout. The renderer uses Linux, Node.js 24+, C++17 with OpenMP, pkg-config, Cairo, PangoCairo, Liberation Serif, Liberation Mono and FFmpeg with libx264 and AAC. No external footage, audio samples, runtime credentials or network calls are needed.

1. Edit [intro.cc](intro.cc) to change the robot, lens, lighting, door, reflection or camera movement. The first six seconds are 144 procedural 3D frames rendered on the CPU.
2. Edit [ruby.cc](ruby.cc) for animated text, code, diagrams and optical effects. [data.mjs](data.mjs) reads the published agent timings, throughput and sampled RSS. Check the labels and subtitles when changing the experiment.
3. Edit the instrumental in [score.mjs](score.mjs). Each beat is half a second. The mix in [ruby.sh](ruby.sh) reprises the opening motif and preserves the ending.
4. Run `./film/ruby.sh stills` for composition checks under `build/film`. Run `./film/ruby.sh` to replace the 1080p24 MP4 and the excerpt GIF in `docs/media`. Both 1280 × 720 renders are composited and scaled to 1920 × 1080. Use `./film/ruby.sh reuse-intro` for subsequent edits without changes to the first shot.

The red lettering on the repository page is drawn by [a small Blood program](lettering/main.blood). Use Blood 0.0.29 and `./film/render.sh lettering` to update [the SVG](../docs/media/wordmark.svg). The visual direction draws on the red typography and code animations of [Blood](https://github.com/anomalyco/blood). All rendered shots and the score were created for BloodStudio. The earlier 36-second print-style cut can still be rebuilt with `./film/render.sh` using rsvg-convert and Noto Sans Black. It replaces the same media files.

## Timeline

| Seconds | Content |
| --- | --- |
| 0–10 | Robot in the hangar, title and red reflections |
| 10–15 | Why the jump is too low |
| 15–22 | Create separate copies and connect MCP or use the CLI |
| 22–35 | Three Luau changes, elapsed times and a separate playtest step |
| 35–50 | Scripted throughput and peak memory without AI inference |
| 50–56 | Launcher status and how to get the kit |
