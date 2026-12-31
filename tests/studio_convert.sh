#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# An invented game goes from Luau to Blood and back, against the local fake
# Roblox: converted, built, played, sent, received, shared.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH"
studio="$root/build/studio"
# The command must come from these sources, whoever built it before.
tmp="$(mktemp -d)"
(cd "$root/studio" && blood build --release forge.main --opt 3 -o "$studio") >"$tmp/built" 2>&1 || { cat "$tmp/built" >&2; rm -rf "$tmp"; exit 1; }
trap 'kill "${server:-}" 2>/dev/null || true; rm -rf "$tmp"' EXIT
fail() { echo "$1" >&2; cat "$tmp/out" >&2; exit 1; }
say() { "$studio" "$@" >"$tmp/out" || { code=$?; cat "$tmp/out" >&2; return $code; }; }
refused() { local want="$1" code=0; shift; "$studio" "$@" >"$tmp/out" || code=$?; [[ $code -ne 0 ]] && grep -q -- "$want" "$tmp/out" || fail "expected a refusal: $want"; }
has() { grep -q -- "$1" "$tmp/out" || fail "missing: $1"; }

# A small game with the scripts below, some of them hundreds of times.
"$studio" new "$tmp/Seed" >/dev/null
"$studio" build "$tmp/Seed" >/dev/null
"$studio" import "$tmp/Seed/build/Seed.rbxl" "$tmp/Made" >/dev/null
src="$tmp/Made/src"
mkdir -p "$src/ReplicatedStorage/Shop" "$src/Workspace/Doors" "$src/StarterPlayer/StarterPlayerScripts"
cat >"$src/ReplicatedStorage/Shop/Prices.luau" <<'LUAU'
--!strict
-- Prix de la boutique 🪙
local Prices = {}

Prices.items = { Sword = 25, Shield = 40, ["Grande potion"] = 5 }

function Prices.of(name: string): number?
	return Prices.items[name]
end

function Prices.total(names: { string }): number
	local sum = 0
	for _, name in names do
		sum += Prices.of(name) or 0
	end
	return sum
end

return Prices
LUAU
printf 'local Players = game:GetService("Players")\r\nlocal player = Players.LocalPlayer\r\nif player then\r\n\tprint("Bonjour " .. player.Name)\r\nend\r\n' \
  >"$src/StarterPlayer/StarterPlayerScripts/Hello.client.luau"
cat >"$tmp/door" <<'LUAU'
local door = script.Parent
local open = false

-- Ouvre puis ferme
local function toggle()
	open = not open
	if door:IsA("BasePart") then
		door.Transparency = if open then 0.5 else 0
	end
end

toggle()
LUAU
for n in $(seq 300); do cp "$tmp/door" "$src/Workspace/Doors/Door$n.server.luau"; done
for n in $(seq 200); do { cat "$tmp/door"; echo "print($n)"; } >"$src/Workspace/Doors/Lamp$n.server.luau"; done
# This one is not a program. Roblox would keep it, and so must we.
echo 'local = 1' >"$src/ReplicatedStorage/Broken.luau"
say build "$tmp/Made"
cp "$tmp/Made/build/Made.rbxl" "$tmp/online.rbxl"

lune run "$root/tests/cloud/server.luau" "$tmp/online.rbxl" 0 >"$tmp/server" 2>&1 &
server=$!
for _ in $(seq 50); do grep -q http "$tmp/server" && break; sleep 0.1; done
export STUDIO_ROBLOX_URL="$(head -1 "$tmp/server")" ROBLOX_API_KEY=fake-key
game="$tmp/Mine"
say pull "$game" 123456
cp -r "$game/src" "$tmp/original"

# Converted: every readable script, nothing else, and the same game.
start=$(date +%s%N)
say convert "$game"
ms=$((($(date +%s%N) - start) / 1000000))
has '"ok":true'; has '"converted":504'; has '"kept":\[{"path":"src/ReplicatedStorage/Broken.luau","line":1,'
[[ $ms -lt 2000 ]] || fail "504 scripts took $ms ms"
[[ $(find "$game/src" -name '*.luau') == "$game/src/ReplicatedStorage/Broken.luau" ]] || fail "Luau files remain"
[[ $(head -1 "$game/src/ReplicatedStorage/Shop/Prices.blood") == '//! luau' ]]
grep -q '^namespace prices$' "$game/src/ReplicatedStorage/Shop/Prices.blood"
start=$(date +%s%N)
say build "$game"; has '"changes":\[\]'
built=$((($(date +%s%N) - start) / 1000000))
cmp "$tmp/online.rbxl" "$game/build/Mine.rbxl"
cp -r "$game/src" "$tmp/blood"
say convert "$game"; has '"converted":0'
diff -r "$tmp/blood" "$game/src"

# Back to Luau: the original texts, byte for byte.
cp -r "$game" "$tmp/Back"
say convert "$tmp/Back" --to luau; has '"converted":504'
diff -r "$tmp/original" "$tmp/Back/src"

# One file, on the output only.
say convert "$tmp/original/ReplicatedStorage/Shop/Prices.luau"
cmp "$tmp/out" "$game/src/ReplicatedStorage/Shop/Prices.blood"
cp "$tmp/out" "$tmp/One.blood"
say convert "$tmp/One.blood"; has 'function Prices.of'
say convert "$tmp/One.blood" --to luau
refused 'déjà en luau' convert "$tmp/original/ReplicatedStorage/Shop/Prices.luau" --to luau
refused '"line":1' convert "$game/src/ReplicatedStorage/Broken.luau"
refused 'src' convert "$tmp/Seed"

# The converted game plays, and a mistake names the Blood file and line.
rm "$game/src/ReplicatedStorage/Broken.luau"
mkdir "$game/play"
printf 'join Mia\ntouch Mia Coin0\nexpect-stat Mia Coins 1\n' >"$game/play/First.play"
say play "$game"; has '"ok":true'
say make "$game"; has '"ok":true'
say sync "$game"; has '"ok":true'
prices="$game/src/ReplicatedStorage/Shop/Prices.blood"
cp "$prices" "$tmp/good"
line=$(($(wc -l <"$prices") + 1))
echo 'let = 1' >>"$prices"
for command in build push sync play; do refused "Prices.blood.*line $line: " "$command" "$game"; done
cp "$tmp/good" "$prices"
cp "$tmp/original/ReplicatedStorage/Shop/Prices.luau" "$game/src/ReplicatedStorage/Shop/Prices.luau"
refused 'Prices.blood.*keep only one' build "$game"
rm "$game/src/ReplicatedStorage/Shop/Prices.luau"

# A change in Blood changes this script alone, online too.
sed -i 's/25/30/' "$prices"
say build "$game"
has '"changes":\["- ReplicatedStorage/Broken","ReplicatedStorage/Shop/Prices Source"\]'
say push "$game"; has '"live":false'
say build "$game"; has '"changes":\[\]'
cmp "$tmp/online.rbxl" "$game/build/Mine.rbxl"

# A friend works in Luau. Untouched Blood scripts follow; one that has no
# Blood form comes back in Luau.
"$studio" pull "$tmp/Friend" 123456 >/dev/null
grep -q 'Sword = 30' "$tmp/Friend/src/ReplicatedStorage/Shop/Prices.luau"
sed -i 's/40/45/' "$tmp/Friend/src/ReplicatedStorage/Shop/Prices.luau"
echo 'local = 2' >"$tmp/Friend/src/Workspace/Doors/Door7.server.luau"
rm "$tmp/Friend/src/Workspace/Doors/Door8.server.luau"
"$studio" push "$tmp/Friend" >/dev/null
say pull "$game"
grep -q '45' "$prices"
[[ -e "$game/src/Workspace/Doors/Door7.server.luau" && ! -e "$game/src/Workspace/Doors/Door7.server.blood" ]] || fail "Door7 should be Luau"
[[ ! -e "$game/src/Workspace/Doors/Door8.server.blood" ]] || fail "Door8 should be gone"
say build "$game"; has '"changes":\[\]'
cmp "$tmp/online.rbxl" "$game/build/Mine.rbxl"

# Both change the same script: neither version is lost.
sed -i 's/45/50/' "$tmp/Friend/src/ReplicatedStorage/Shop/Prices.luau"
"$studio" push "$tmp/Friend" >/dev/null
sed -i 's/45/55/' "$prices"
refused '"conflicts":\["src/ReplicatedStorage/Shop/Prices.blood"\]' pull "$game"
grep -q '55' "$prices"

# Sharing sends the Blood files to the other machines.
git init -q --bare "$tmp/remote.git"
git -C "$game" init -q -b main
git -C "$game" config user.name Test
git -C "$game" config user.email test@example.invalid
git -C "$game" remote add origin "$tmp/remote.git"
git -C "$game" add -A
git -C "$game" commit -qm start
git -C "$game" push -qu origin main
sed -i 's/55/60/' "$prices"
say share "$game"; has 'publié'
git -C "$tmp/remote.git" show main:src/ReplicatedStorage/Shop/Prices.blood | grep -q 60
# A ready part added to the game travels too.
"$build/studio" add "$game" monnaie >/dev/null
say share "$game"; has 'publié'
for path in studio.kits code/server/Monnaie.blood ui/Monnaie.ui; do git -C "$tmp/remote.git" show "main:$path" >/dev/null; done
echo "studio convert passed: 504 scripts converted in $ms ms, built in $built ms"
