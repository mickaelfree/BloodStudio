#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The movements of kits/mouvements: checks, pictures of R15 and R6, files for
# Studio. With --tools, only builds the program. Nothing here can reach Roblox.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"

build="$root/build/anim-test"
# Copies, never links: this folder is emptied each time.
[[ ! -L "$build" ]] || { echo "$build must not be a link" >&2; exit 1; }
rm -rf "${build:?}/src"
mkdir -p "$build/src/vendor"
for name in rbxl mesh render anim tied vendor/lz4; do cp -r "$root/studio/$name" "$build/src/$name"; done
rm -f "$build/src/tied/"*_tests.blood && sed -i '/test_/d' "$build/src/tied/package.blood"
printf 'Workspace {\n    members: ["rbxl", "mesh", "render", "anim", "anim/cli", "tied", "vendor/lz4"]\n    toolchain: "0.0.29"\n}\n' > "$build/src/workspace.blood"
cp "$root/studio/package.lock" "$build/src/package.lock"
(cd "$build/src" && blood build --release anim_cli.main --opt 2 -o ../anim >&2)
[[ "${1:-}" != --tools ]] || exit 0

fail() { echo "studio_anim: $1" >&2; exit 1; }
(cd "$build/src" && blood lint anim && blood lint anim/cli && blood test anim) || fail "the package is wrong"

# Every movement of the kit is good.
"$build/anim" "$root/kits/mouvements" --all || fail "a movement breaks a rule"
# The kit plays what anims/ says today.
"$build/anim" "$root/kits/mouvements" --code "$build/Poses.blood" >/dev/null
cmp "$build/Poses.blood" "$root/kits/mouvements/code/shared/MouvementsPoses.blood" || fail "MouvementsPoses.blood is old: anim kits/mouvements --code kits/mouvements/code/shared/MouvementsPoses.blood"

# Two drawings are the same, byte for byte, and the two bodies differ.
for turn in 1 2; do
    rm -rf "$build/$turn" && mkdir -p "$build/$turn" && cp -r "$root/kits/mouvements/anims" "$build/$turn/anims"
    "$build/anim" "$build/$turn" poings --film --rbxm >/dev/null || fail "no picture"
done
for name in poings-r15.png poings-r6.png poings.png poings-r15.rbxm poings-r6.rbxm; do cmp "$build/1/build/anims/$name" "$build/2/build/anims/$name" || fail "$name: two drawings differ"; done
! cmp -s "$build/1/build/anims/poings-r15.png" "$build/1/build/anims/poings-r6.png" || fail "R6 looks like R15"

# A bad movement stops with 2 and says why; a wrong order draws nothing.
printf 'dit un pied qui glisse\nduree 1\npose 0\n pied_d 0.5 0\n pied_g -0.5 0\npose 0.5\n pied_d 0.5 1\npose 1\n' > "$build/1/anims/mauvais.anim"
code=0; said="$("$build/anim" "$build/1" mauvais --check)" || code=$?
[[ $code -eq 2 && "$said" == *"glisse: pied droit"* ]] || fail "a sliding foot is accepted: $said"
# What a play saw is drawn too, and the same twice. Nothing to draw is said.
line='# suite essai 0.10 '
for letter in A B C; do line+="${letter}gWgWgWgWgWgW"; done
printf '{"log":["%s"]}\n' "$line" > "$build/vu.json"
for turn in 1 2; do "$build/anim" "$build/$turn" --suite "$build/vu.json" >/dev/null || fail "no suite"; done
cmp "$build/1/build/anims/suite-essai.png" "$build/2/build/anims/suite-essai.png" || fail "two suites differ"
! "$build/anim" "$build/1" --suite "$build/1/anims/mauvais.anim" >/dev/null 2>&1 || fail "an empty suite is accepted"
for bad in "nothing" "../poings" "poings --unknown"; do
    # shellcheck disable=SC2086
    ! "$build/anim" "$build/1" $bad >/dev/null 2>&1 || fail "accepted: $bad"
done
# Two words give a movement that is good; what was changed by hand stays.
printf 'geste saluer\nnom bonjour\n' > "$build/fiche"
"$build/anim" "$build/1" --neuf "$build/fiche" --check | grep -q '^bonjour: bon' || fail "a fiche gives a bad movement"
"$build/anim" "$build/1" --neuf "$build/fiche" --check >/dev/null || fail "the same fiche twice is refused"
echo "# mine" >> "$build/1/anims/bonjour.anim"
! "$build/anim" "$build/1" --neuf "$build/fiche" --check >/dev/null 2>&1 || fail "a fiche covers what was changed by hand"
# A game adds its own movements to those of the kit.
mkdir -p "$build/jeu/anims" && cp "$build/1/anims/bonjour.anim" "$build/jeu/anims/"
"$build/anim" "$root/kits/mouvements" --avec "$build/jeu" --code "$build/Avec.blood" >/dev/null || fail "--avec"
grep -q ' bonjour: Table' "$build/Avec.blood" && grep -q ' monter: Table' "$build/Avec.blood" || fail "--avec forgets a movement"
# The coach has nothing grave to say of our own movements, and mends a bad step.
for file in "$root"/kits/mouvements/anims/*.anim "$root"/kits/mouvements/atelier/anims/*.anim; do
    cp "$file" "$root/kits/mouvements/anims/poses.txt" "$build/1/anims/"
    "$build/anim" coach "$build/1/anims/$(basename "$file")" > "$build/coach.txt" || fail "the coach: $(cat "$build/coach.txt")"
done
printf 'duree 1\nappui pied_g 0 1\npose 0\n pied_d 0.5 -0.6\n pied_g -0.5 0.2\npose 0.5\n pied_d 0.5 0.1 -0.25\npose 1\n pied_d 0.5 0.6\n' > "$build/1/anims/brut.anim"
code=0; "$build/anim" coach "$build/1/anims/brut.anim" > "$build/coach.txt" || code=$?
[[ $code -eq 2 ]] && grep -q 'sol: pied droit' "$build/coach.txt" || fail "the coach misses a foot in the floor"
cp "$build/1/build/anims/brut-corrige.anim" "$build/1/anims/brut.anim"
"$build/anim" coach "$build/1/anims/brut.anim" >/dev/null || fail "what the coach mended is still wrong"
"$build/anim" "$build/1" --planche >/dev/null && [[ -s "$build/1/build/anims/planche.png" ]] || fail "--planche"
echo "studio_anim: ok"
