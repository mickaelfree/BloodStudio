# Three AI agents. One Roblox project.

[Watch the film](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4) · [French subtitles](../docs/media/BloodStudio.fr.srt) · [Benchmark](../results/AGENTS.md)

This 36-second film includes an animated diagram of the three Jump Lab platforms and a real-time replay of three coding tasks. The intermediate bars show elapsed time as a fraction of each observed interval. Only the read start and checked build finish were timed. The diagram illustrates the task. Use a playtest to assess gameplay.

## Edit and build

Run from the root of the source checkout. The renderer uses Linux, Node.js 24+, C++17, pkg-config, Cairo, PangoCairo, rsvg-convert, Noto Sans Black, Liberation Mono and FFmpeg with libx264 and AAC. No external footage, samples, runtime credentials or network calls are needed.

1. Edit [the lettering](lettering/main.blood). With Blood 0.0.26 available, run `./film/render.sh lettering` to replace the checked-in [SVG](../docs/media/wordmark.svg). The type was drawn for this project, inspired by the ink-red lettering of [Blood](https://github.com/anomalyco/blood).
2. Edit the composition in [press.cc](press.cc). [data.mjs](data.mjs) feeds the recorded timings, counts and RSS from the results folder to the renderer. Update the copy, the labels and the subtitle file when changing the experiment.
3. Edit the synthesized score in [score.mjs](score.mjs). Each beat is half a second. Listen to a draft with `node film/score.mjs build/score.wav` after creating the build directory.
4. Run `./film/render.sh stills` for ten composition checks under `build/film`. Run `./film/render.sh` to replace the 1080p30 MP4 and the shorter 800-pixel GIF in `docs/media`. The GIF is a sped-up excerpt.

## Timeline

| Seconds | Content |
| --- | --- |
| 0–6 | Wordmark, Jump Lab and three assignments |
| 6–10 | Copy the MCP config or use the CLI |
| 10–17 | Three overlapping AI tasks, using the original completion times |
| 17–20 | Verified builds and the separate playtest step |
| 20–28 | Scripted throughput and RAM, with no inference |
| 28–36 | Desktop launchers, OS test status and GitHub |
