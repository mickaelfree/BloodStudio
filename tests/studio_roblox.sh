#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The whole life of an existing game against the local fake Roblox.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
studio="$root/build/studio"
tmp="$(mktemp -d)"
trap 'kill "${server:-}" 2>/dev/null || true; rm -rf "$tmp"' EXIT
say() { "$studio" "$@" >"$tmp/out" || { code=$?; cat "$tmp/out" >&2; return $code; }; }
refused() { local want="$1" code=0; shift; "$studio" "$@" >"$tmp/out" || code=$?; [[ $code -ne 0 ]] && grep -q "$want" "$tmp/out" || { echo "expected a refusal: $want" >&2; cat "$tmp/out" >&2; exit 1; }; }
has() { grep -q -- "$1" "$tmp/out" || { echo "missing: $1" >&2; cat "$tmp/out" >&2; exit 1; }; }

# The place online starts as a small game made here.
"$studio" new "$tmp/Seed" >/dev/null
"$studio" build "$tmp/Seed" >/dev/null
cp "$tmp/Seed/build/Seed.rbxl" "$tmp/online.rbxl"
lune run "$root/tests/cloud/server.luau" "$tmp/online.rbxl" 0 >"$tmp/server" 2>&1 &
server=$!
for _ in $(seq 50); do grep -q http "$tmp/server" && break; sleep 0.1; done
export STUDIO_ROBLOX_URL="$(head -1 "$tmp/server")" ROBLOX_API_KEY=fake-key
game="$tmp/Mine"

say pull "$game" 123456
say build "$game"; has '"changes":\[\]'
cmp "$tmp/online.rbxl" "$game/build/Mine.rbxl"
grep -q 'coins' "$game/src/ServerScriptService/Main.server.luau"

# An addition never erases an object that has the same name.
mkdir "$game/maps"
printf 'add Tower 0 10 0 4 20 4\n' >"$game/maps/Arena.scene"
refused "existe déjà" build "$game"
rm -r "$game/maps"

# The simulator plays an existing game, and reports a script it cannot read
# without stopping the others.
mkdir "$game/play"
printf 'join Mia\ntouch Mia Coin0\nexpect-stat Mia Coins 1\n' >"$game/play/First.play"
say play "$game"; has '"ok":true'
echo 'local = 1' >"$game/src/ServerScriptService/Broken.server.luau"
refused 'Broken' play "$game"; has '"failed":\[\]'
rm "$game/src/ServerScriptService/Broken.server.luau"

# Edit a script, a property and add a map written in Blood.
echo '-- edited' >>"$game/src/ServerScriptService/Main.server.luau"
echo 'set Workspace/Arena/Ground Transparency 0.5' >"$game/changes/look.edit"
mkdir "$game/maps"
printf 'add Tower 0 10 0 4 20 4\npaint 16711680\n' >"$game/maps/Tower.scene"
say build "$game"; has 'Main'; has Transparency; has 'Tower'
say push "$game"; has '"live":false'
cmp "$tmp/online.rbxl" "$game/build/Mine.rbxl"
test ! -e "$game/changes/look.edit"
say build "$game"
cmp "$tmp/online.rbxl" "$game/build/Mine.rbxl"

# Deleting the map removes it from the game, and nothing else.
rm "$game/maps/Tower.scene"
refused "celui de studio.game" push "$game" --live 999
say push "$game" --live 123456; has '"live":true'
lune run "$root/tests/studio_place.luau" "$tmp/online.rbxl"
! grep -q Tower "$game/tree.txt"

# Someone else publishes. Nothing is sent before their work is received.
"$studio" pull "$tmp/Friend" 123456 >/dev/null
echo '-- friend' >>"$tmp/Friend/src/ReplicatedStorage/Rules.luau"
"$studio" push "$tmp/Friend" >/dev/null
echo 'set Workspace/Arena/Ground Transparency 0.25' >"$game/changes/look.edit"
refused "studio pull" push "$game"
say pull "$game"
grep -q -- '-- friend' "$game/src/ReplicatedStorage/Rules.luau"
say push "$game"

# Both change the same script: neither version is lost.
"$studio" pull "$tmp/Friend" >/dev/null
echo '-- theirs' >>"$tmp/Friend/src/ReplicatedStorage/Rules.luau"
"$studio" push "$tmp/Friend" >/dev/null
echo '-- mine' >>"$game/src/ReplicatedStorage/Rules.luau"
refused 'conflicts.*Rules' pull "$game"
grep -q -- '-- mine' "$game/src/ReplicatedStorage/Rules.luau"

# A game born here replaces a place only when asked explicitly.
echo 'place 123456' >>"$tmp/Seed/studio.game"
refused "remplacer enti" push "$tmp/Seed"
ROBLOX_API_KEY=wrong refused "" versions "$game"
echo "studio Roblox cycle passed"
