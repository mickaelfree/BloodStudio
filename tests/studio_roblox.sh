#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The whole life of an existing game against the local fake Roblox.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
studio="$root/build/studio"

# The same life twice, at the same time: through curl, and through Blood alone
# with TLS. Both servers are on this machine.
if [[ -z "${ROAD:-}" ]]; then
  export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
  mkdir -p "$root/build/cloud-proof"
  (cd "$root/studio/cloud/https" && blood check && blood lint && blood test && blood build --release https.main --opt 2 -o "$root/build/bloodstudio-https")
  (cd "$root/tests/cloud/witness" && blood check && blood lint && blood build --release witness.main --opt 2 -o "$root/build/cloud-proof/witness")
  ROAD=curl bash "$0" & curl=$!
  ROAD=blood bash "$0" & blood=$!
  failed=0
  wait "$curl" || { echo "failed through curl" >&2; failed=1; }
  wait "$blood" || { echo "failed through Blood" >&2; failed=1; }
  exit $failed
fi
tmp="$(mktemp -d)"
trap 'kill "${server:-}" 2>/dev/null || true; rm -rf "$tmp"' EXIT
say() { "$studio" "$@" >"$tmp/out" || { code=$?; cat "$tmp/out" >&2; return $code; }; }
refused() { local want="$1" code=0; shift; "$studio" "$@" >"$tmp/out" || code=$?; [[ $code -ne 0 ]] && grep -q "$want" "$tmp/out" || { echo "expected a refusal: $want" >&2; cat "$tmp/out" >&2; exit 1; }; }
has() { grep -q -- "$1" "$tmp/out" || { echo "missing: $1" >&2; cat "$tmp/out" >&2; exit 1; }; }

# The place online starts as a small game made here.
"$studio" new "$tmp/Seed" >/dev/null
"$studio" build "$tmp/Seed" >/dev/null
cp "$tmp/Seed/build/Seed.rbxl" "$tmp/online.rbxl"
if [[ $ROAD == blood ]]; then
  WITNESS_IDLE=60 "$root/build/cloud-proof/witness" "$tmp/online.rbxl" >"$tmp/server" 2>&1 &
else
  lune run "$root/tests/cloud/server.luau" "$tmp/online.rbxl" 0 >"$tmp/server" 2>&1 &
fi
server=$!
for _ in $(seq 50); do grep -q http "$tmp/server" && break; sleep 0.1; done
export STUDIO_ROBLOX_URL="$(head -1 "$tmp/server")" ROBLOX_API_KEY=fake-key
if [[ $ROAD == blood ]]; then
  STUDIO_ROBLOX_URL="$(sed -n 2p "$tmp/server")"
  export STUDIO_HTTPS="$root/build/bloodstudio-https" SSL_CERT_FILE="$tmp/online.rbxl.versions/authority.pem"
fi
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
echo "studio Roblox cycle passed ($ROAD)"
