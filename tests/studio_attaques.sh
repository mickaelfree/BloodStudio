#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The pictures and the films of the attacks: the same twice, something new at
# each moment, few grains for a phone. Rules and cheaters: build/studio proof kits.
# With an argument, the films go there. With --tool, only builds the program.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
build="$root/build/vfx-test"
out="${1:-}"
fail() { echo "studio_attaques: $1" >&2; exit 1; }
[[ -x "$root/build/studio" && -x "$root/build/bloodstudio-luau" ]] || fail "run make game-tools first"

# A workspace of its own, until studio/workspace.blood names vfx.
[[ ! -L "$build" ]] || fail "$build must not be a link"
rm -rf "${build:?}/src"
mkdir -p "$build/src/vendor"
for name in rbxl mesh render vfx vendor/lz4; do cp -r "$root/studio/$name" "$build/src/$name"; done
printf 'Workspace {\n    members: ["rbxl", "mesh", "render", "vfx", "vendor/lz4"]\n    toolchain: "0.0.29"\n}\n' >"$build/src/workspace.blood"
cp "$root/studio/package.lock" "$build/src/package.lock"
(cd "$build/src" && blood build --release vfx.main --opt 3 -o ../vfx >&2)
cp "$build/vfx" "$root/build/bloodstudio-vfx.new" && mv "$root/build/bloodstudio-vfx.new" "$root/build/bloodstudio-vfx"
[[ "$out" != --tool ]] || exit 0
vfx="$root/build/bloodstudio-vfx"
(cd "$build/src/vfx" && blood check && blood lint && blood test --timeout 90) >"$build/blood.txt" 2>&1 & blood=$!

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
game="$tmp/Game"
"$root/build/studio" new "$game" >/dev/null
"$root/build/studio" add "$game" attaques >/dev/null
[[ -n "$out" ]] || out="$tmp/films"
mkdir -p "$out"

"$vfx" "$game" images >"$tmp/a.json" & one=$!
cp -r "$game" "$tmp/Again"
"$vfx" "$tmp/Again" images >"$tmp/b.json" & two=$!
wait $one && wait $two || { cat "$tmp/a.json" "$tmp/b.json" >&2; fail "no pictures"; }
diff -r "$game/build/vfx/images" "$tmp/Again/build/vfx/images" || fail "two runs give other pictures"

film() {
  local name=$1 most
  "$vfx" "$game" "$name" -o "$out/$name.png" >"$tmp/$name.json" || { cat "$tmp/$name.json" >&2; return 1; }
  "$vfx" "$game" "$name" -o "$tmp/$name-again.png" >/dev/null
  cmp "$out/$name.png" "$tmp/$name-again.png" || { echo "$name: two films differ" >&2; return 1; }
  "$vfx" "$game" "$name" --simple --doux -o "$tmp/$name-simple.png" >"$tmp/$name-simple.json"
  "$vfx" "$game" "$name" --sans-images -o "$tmp/$name-bare.png" >/dev/null
  most="$(grep -o '"particles":[0-9]*' "$tmp/$name.json" | cut -d: -f2)"
  [[ "$(grep -o '"at"' "$tmp/$name.json" | wc -l)" -ge 9 && "$most" -ge 5 && "$most" -le 150 ]] || { cat "$tmp/$name.json" >&2; return 1; }
  echo "ok   $name: $most particles at most, simple $(grep -o '"particles":[0-9]*' "$tmp/$name-simple.json" | cut -d: -f2)"
}
jobs=()
for name in $(grep -oE '^ +[a-z]+: Table \{$' "$root/kits/attaques/code/shared/AttaquesSettings.blood" | tr -d ' :{' | sed 's/Table//'); do film "$name" & jobs+=($!); done
[[ ${#jobs[@]} -gt 0 ]] || fail "no attack in the settings"
for job in "${jobs[@]}"; do wait "$job" || fail "a film is wrong"; done

# What is refused says why, and nothing is written.
refused() { local want=$1 code=0; shift; "$vfx" "$@" >"$tmp/no" || code=$?; [[ $code -eq 2 ]] && grep -q -- "$want" "$tmp/no" || { cat "$tmp/no" >&2; fail "expected a refusal: $want"; }; }
refused 'is not in AttaquesSettings' "$game" inconnue
refused 'small simple name' "$game" '../x'
refused 'no game in' "$tmp/none" orbe
refused 'usage' "$game"
"$root/build/studio" new "$tmp/Empty" >/dev/null
refused 'no attacks in' "$tmp/Empty" orbe
wait $blood || { cat "$build/blood.txt" >&2; fail "blood check, lint or test"; }
tail -2 "$build/blood.txt"
echo "studio attaques test passed"
