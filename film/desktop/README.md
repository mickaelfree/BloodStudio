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
