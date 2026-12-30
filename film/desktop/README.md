# Native editor screencast

The silent clip shows the Linux GTK editor running the included Sky Islands
sample. A scripted input trace orbits the camera, edits and duplicates a part,
opens Main.luau and starts Play. The default script makes the centre platform
blue. The character jumps twice and Stop restores the original colour. The last two close-ups show the Open Cloud form and the signed-out account menu. No browser, real account or Roblox network request is used.

Frames come from the GTK window's rendered content, with no overlays.
The trace replaces the self-test driver **only in a disposable build**. Play
uses the normal simulator at 1/48 second per frame, shown at 24 frames per
second so the jumps play at half speed. This recording is a demonstration. It provides no
performance measurement.

## Reproduce

Use the editor build prerequisites, Python 3, FFmpeg with libx264 and a Linux
graphical session. First build the Luau helper in the repository. From this
directory run the following command, passing the absolute path to the checkout
and a new video filename.

```sh
python3 record.py /path/to/BloodStudio editor.mp4
```

Leave the window alone during capture. An optional `--sink` argument accepts
a headless Wayland test runner that starts the command given as its arguments.
To keep each captured PNG, add `--frames new-directory`. The output is 576
frames, 24 seconds. Each dialog is shown at a larger scale with side padding. The window size may differ with display settings.

## Blood Photo

Use the [source build](../../docs/PHOTO.md) with Node.js, Python 3 and FFmpeg including drawtext and libx264. Run the synthetic desktop check with `--keep build` and the [Fusion test with MP4 enabled](../../docs/FUSION.md). Use only those two disposable output folders. From the repository root run

```sh
python3 film/desktop/photo.py "$desktop_case" "$fusion_case" build/BloodPhoto.mp4
```

The silent 17-second edit shows the synthetic orbit, the native photo panel with its own camera angle, then the three final [MCP recipes](../../results/atelier-photo.json) reproduced via CLI in temporary copies. It checks hashes and prints any differences. Fonts and video decoding can change the pixels. This is a montage, with the final exports held for three seconds each. It does not show real-time processing or a live game. Keep recordings private until reviewed.
