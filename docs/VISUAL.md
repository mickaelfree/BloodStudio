# Desktop visual comparison

On 30 December 2026, two Linux builds of BloodStudio opened the same synthetic `edited.rbxlx` that was captured in the installed Rustudio 0.11.3. The source target is Rustudio 0.11.5 at [a00f0eb](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df). The installed binary differs from that revision. No comparison to the official Roblox Studio application has been made.

The GTK test creates the 27-Part file and a single script. Rustudio reopened it and confirmed the count, script bytes and a limited Play result. Both screenshots cover the 1,360 × 781 client area at scale 1, in Edit mode with the initial selection empty and Home visible. The first BloodStudio build used [df5978c](https://github.com/mickaelfree/BloodStudio/commit/df5978ca37fb6998cdfded7e1a36ed0d45eef54e) with a capture hook. Its camera, palette and layout differed. The new build opens at (0, 20, 20) looking at the origin and uses a 70° vertical field of view. The camera, panes and colours are part of the measurement.

| Whole frame | Exact RGB matches | Mean absolute channel error out of 255 |
| --- | ---: | ---: |
| Previous desktop | 0 of 1,062,160 | 70.73 |
| Before wardrobe and Photo | 842,684 of 1,062,160 (79.34%) | 6.48 |
| Current desktop | 840,084 of 1,062,160 (79.09%) | 6.77 |

The strict score counts pixels where all three 8-bit RGB channels agree at the same coordinate. A one-level change fails that test. Large solid backgrounds can dominate it. The mean error averages all absolute channel differences. No masks, translations or scaling were applied. The comparison includes the different Output text, product name, Toolbox content and the visible Sign in label in the top bar. The log in the local reference contains machine-specific details. Only the [numeric report](../results/desktop-visual.json) is shared.

## Ribbon by tab

Only the 1,360 × 59 strip below the tabs is scored here. The tab strip itself is in the test_bar region of the full-frame report. The reference Plugins ribbon is empty. This branch adds built-in modeling, translation, film, photo and agent review commands. The Home frame lost 2,600 exact matches since the last measurement. The ribbon, toolbox and viewport changed. Avatar and Plugins also changed in their respective captures.

| Tab | Exact pixels | Mean absolute channel error |
| --- | ---: | ---: |
| Home | 74.28% | 17.98 |
| Model | 76.58% | 17.43 |
| Avatar | 83.31% | 11.68 |
| UI | 90.99% | 6.37 |
| Script | 84.79% | 10.92 |
| Plugins | 96.18% | 4.20 |

The viewport region including its border measured 1.21 levels of mean channel error. Lighting, antialiasing and font rasterization still differ. The exact matches do not establish feature coverage, speed or input behavior. Most Avatar and UI commands are disabled. Third-party plugins are unsupported. The [desktop guide](DESKTOP.md) describes the actual commands and offline tests.

## Reproduce

Use the [Linux setup](DESKTOP.md#build-and-verify) and Pillow. Use a disposable home and no logged-in account. Run the synthetic test and open its exported edited.rbxlx on both sides. The commands below assume a configured Wayland test display, `case_dir` set to the folder printed by check_desktop.py, and a private reference frame at `reference.png`. The reference used a software Vulkan renderer, the candidate used Cairo. Toolkits and fonts affect the result.

```sh
python3 tools/check_desktop.py --display-wrapper build/test-display --keep build
export GSK_RENDERER=cairo GTK_THEME=Adwaita:dark GTK_A11Y=none GSETTINGS_BACKEND=memory
build/test-display build/BloodStudio --capture build "$case_dir/edited.rbxlx"
python3 tools/compare_desktop.py reference.png "$capture_dir/editor.png"
```

Set `capture_dir` to the new folder printed by --capture before comparing. The command creates a new private directory inside the supplied parent. It saves Home as editor.png plus five ribbon frames in tab order and quits. For each corresponding reference tab, use the same comparison command with its two PNGs and take the ribbon object from the regions result. Preserve the source hash and resolution when comparing later builds. Keep all images containing personal data local.
