#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Merge task branches, prove the result, and push only when every check passes.
# Usage: bash tools/integrate.sh [TASK…]   (TASK is the name after task/)
# It takes about four minutes: run it in the background. Logs: build/integrate/.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"
unset ROBLOX_API_KEY BLOOD_TOOLCHAIN
L="$PWD/build/integrate"; mkdir -p "$L"
stop() { echo "NOT PUSHED: $1"; exit 1; }
git fetch -q
for b in "$@"; do git merge -q --no-ff "origin/task/$b" -m "Merge task/$b"; done
(cd studio && blood check && blood lint && blood build --release forge.main --opt 3 -o ../build/studio &&
  blood build --release studio_audio.main --opt 3 -o ../build/bloodstudio-audio &&
  blood build --release ux.main --opt 3 -o ../build/bloodstudio-ux && bash styles/build.sh &&
  blood build --release vfx.main --opt 3 -o ../build/bloodstudio-vfx &&
  blood build --release model_view.main --opt 2 -o ../build/bloodstudio-model &&
  blood build --release anim_cli.main --opt 2 -o ../build/bloodstudio-anim && bash ../tools/build-tools.sh) >"$L/build.log" 2>&1 || { tail -12 "$L/build.log"; stop build; }
(cd studio/cloud/https && blood pkg fetch && blood build --release https.main --opt 2 -o ../../../build/bloodstudio-https) >"$L/https.log" 2>&1 || { tail "$L/https.log"; stop https; }
(cd references && blood build --release references.main --opt 2 -o ../build/references) >"$L/references.log" 2>&1 || { tail "$L/references.log"; stop references; }
(cd agents && blood build --release copies.main --opt 2 -o ../build/bloodstudio-copies) >"$L/copies.log" 2>&1 || { tail "$L/copies.log"; stop copies; }
(cd sculta && blood build --release scultab.main --opt 3 -o ../build/sculta-blood) >"$L/sculta.log" 2>&1 || { tail "$L/sculta.log"; stop sculta; }
(cd studio && blood test --timeout 90) >"$L/blood.log" 2>&1 & a=$!
build/studio proof roblox --strict >"$L/roblox.log" 2>&1 & b=$!
build/studio proof recipe smoke context --strict >"$L/smoke.log" 2>&1 & c=$!
build/studio proof places --strict >"$L/games.log" 2>&1 & d=$!
bad=""
wait $a || bad+=" blood"; wait $b || bad+=" roblox"; wait $c || bad+=" smoke"; wait $d || bad+=" games"
for n in $bad; do echo "FAILED $n"; tail -8 "$L/$n.log"; done
[[ -z "$bad" ]] || stop "$bad"
build/studio proof sim --strict >"$L/sim.log" 2>&1 || { tail -5 "$L/sim.log"; stop sim; }
export L
each() { xargs -P2 -I{} sh -c 'timeout 400 bash tests/{}.sh >"$L/{}.log" 2>&1 || { echo "FAILED {}"; tail -5 "$L/{}.log"; exit 1; }'; }
build/studio proof kits game --strict >"$L/proof.log" 2>&1 || { tail -12 "$L/proof.log"; stop "kits and games"; }
for d in kits/tests/mesures/passage kits/tests/ressenti/epreuve tests/pieges/epreuve tests/pieges-deux/epreuve studio/cloud/https references agents tools/outils tools/leger; do
  (cd "$d" && blood check && blood lint && blood test --timeout 90) >"$L/apart.log" 2>&1 || { tail -12 "$L/apart.log"; stop "$d"; }
done
(cd docs/epreuve && blood check && blood lint && blood test --timeout 300) >"$L/pages.log" 2>&1 || { tail -12 "$L/pages.log"; stop pages; }
build/studio proof judge find stats models --strict >"$L/proof2.log" 2>&1 || { tail -12 "$L/proof2.log"; stop "find, stats, models"; }
printf '%s\n' studio_styles studio_ux studio_robot studio_sons studio_anim studio_attaques | each || stop tests
# The window, two tests at a time.
export GSK_RENDERER=cairo GTK_A11Y=none GSETTINGS_BACKEND=memory
{ make luau && python3 tools/build_native.py; } >"$L/window.log" 2>&1 || { tail -5 "$L/window.log"; stop window; }
printf '%s\n' studio_editor studio_roblox_editor studio_view studio_effects studio_boards studio_play studio_play_gui studio_render | each || stop "window tests"
tail -1 "$L/blood.log"
git push -q
git log -1 --format="every check passed, pushed %h"
