#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the test player in its own workspace, with the screen part of the simulator.
set -euo pipefail
root="$(cd "$(dirname "$0")/../../.." && pwd)"
export BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.26}"
space="$root/build/gui-tests"
mkdir -p "$space/sim" "$space/player"
rm -f "$space"/sim/*.blood "$space"/player/*.blood
cp "$root"/studio/sim/*.blood "$space/sim/"
cp "$root"/tests/sim/player/*.blood "$space/player/"
# Until existing.blood joins the screen part itself.
grep -q 'EXISTING_GUI' "$space/sim/existing.blood" || sed -i 's/\$EXISTING_PLAY/$EXISTING_PLAY$EXISTING_GUI/' "$space/sim/existing.blood"
grep -q 'EXISTING_GUI' "$space/sim/existing.blood"
orders="$space/sim/existing_live.blood"
grep -q '__gui_screen' "$orders" || sed -i 's/^\tif camera then put(camera, dataOf(camera), "ViewportSize", screen) end$/&\n\t__gui_screen(screen.X, screen.Y)/' "$orders"
grep -q '__gui_click' "$orders" || sed -i 's/^\tif item\[1\].info.is.GuiButton then$/\tif item[1].info.is.GuiObject then __gui_click(name, tonumber(id)) return end\n&/' "$orders"
grep -q '__gui_screen' "$orders" && grep -q '__gui_click' "$orders"
printf 'Workspace {\n    members: ["sim", "player"]\n    toolchain: "0.0.26"\n}\n' >"$space/workspace.blood"
cd "$space"
blood check >/dev/null
blood build --release simplayer.main --opt 2 -o "$root/build/guiplayer" >/dev/null
