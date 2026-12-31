#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Prove that an existing Roblox game loses nothing on its way through studio.
# Nothing here can reach Roblox. Usage: run.sh [STUDIO]
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH"
for tool in blood lune curl make; do
  command -v "$tool" >/dev/null || { echo "Missing $tool: run bash tools/cloud-setup.sh" >&2; exit 2; }
done

# Always the command of these sources, unless another one is given.
if [[ $# -gt 0 ]]; then studio="$(realpath "$1")"; else
  studio="$root/build/studio"
  make -C "$root" game-tools >"$root/build/roblox-make.log" 2>&1 || { tail -30 "$root/build/roblox-make.log" >&2; exit 1; }
fi

# Real files made by Roblox Studio, at a fixed version, never stored in Git.
commit=ed5377b14aa6e178ed5da8cae152d7db9bf37960
digest=ff864708bea73d3423acc0c33f89ffd7729b491d1caa4c0cd24253cf51793753
cache="$root/build/rbx-test-files-$commit"
sum() { find "$1" -name 'binary.rbx*' | LC_ALL=C sort | xargs cat | sha256sum | cut -d' ' -f1; }
if [[ ! -d "$cache" ]] || [[ "$(sum "$cache")" != "$digest" ]]; then
  mkdir -p "$cache"
  curl --proto '=https' -fLsS --retry 3 "https://codeload.github.com/rojo-rbx/rbx-test-files/tar.gz/$commit" \
    | tar xz -C "$cache" --strip-components=1
  [[ "$(sum "$cache")" == "$digest" ]] || { echo "rbx-test-files: unexpected content" >&2; exit 1; }
fi

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir "$work/fixtures" "$work/scenarios" "$work/mutants"
while IFS= read -r file; do
  cp "$file" "$work/fixtures/$(basename "$(dirname "$file")").${file##*.}"
done < <(find "$cache" -name 'binary.rbx*')

cd "$root/tests/roblox"
lune run generate --out "$work/games"
# Side by side; every part speaks, even when another one fails.
lune run selftest "$work/games" "$work/fixtures" >"$work/selftest.log" 2>&1 & one=$!
lune run scenarios "$studio" "$work/games" "$work/scenarios" "$root" "$work/fixtures" >"$work/scenarios.log" 2>&1 & two=$!
lune run mutate "$studio" "$work/games" "$work/mutants" "$root" "$work/fixtures" >"$work/mutate.log" 2>&1 & three=$!
code=0
wait "$one" || code=1
wait "$two" || code=1
wait "$three" || code=1
# Lune complains in its own words about damaged files: keep only our report.
cat "$work/selftest.log" "$work/scenarios.log"
sed -n '/damaged files:/,$p' "$work/mutate.log"
grep -q 'damaged files:' "$work/mutate.log" || { tail -20 "$work/mutate.log"; code=1; }
[[ $code -eq 0 ]] && echo "existing Roblox games: all passed in ${SECONDS} s" || echo "existing Roblox games: FAILED" >&2
exit "$code"
