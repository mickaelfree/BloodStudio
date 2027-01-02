#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Draws invented places with studio/render. With --tools, only builds the
# programs. Everything is checked twice: with the best engine there is, then with
# the processor alone (--processor). Nothing here can reach Roblox.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"

# The makers of places live in tests/, outside studio/, so they need a workspace.
build="$root/build/render-test"
# Copies, never links: this folder is emptied each time.
if [[ "${1:-}" == --processor ]]; then export BLOODSTUDIO_ENGINE=cpu; else
[[ ! -L "$build" ]] || { echo "$build must not be a link" >&2; exit 1; }
rm -rf "${build:?}/src"
mkdir -p "$build/src/vendor"
for name in rbxl rbxlx mesh render proof vendor/lz4 vendor/xml; do cp -r "$root/studio/$name" "$build/src/$name"; done
cp -r "$root/tests/render/scenes" "$build/src/scenes"
printf 'Workspace {\n    members: ["rbxl", "rbxlx", "mesh", "render", "render/cli", "proof", "scenes", "vendor/lz4", "vendor/xml"]\n    toolchain: "0.0.29"\n}\n' > "$build/src/workspace.blood"
cp "$root/studio/package.lock" "$build/src/package.lock"
(cd "$build/src" && blood build --release render_cli.main --opt 3 -o ../render-bin >&2 && blood build --release scenes.main --opt 3 -o ../scenes-bin >&2)
[[ "${1:-}" != --tools ]] || exit 0
fi

out="$build/out"
mkdir -p "$out"
export BLOODSTUDIO_ASSETS="$out/assets"
"$build/scenes-bin" "$out"
mkdir -p "$out/screens-of" && rm -rf "$out/screens-of/screens" && cp -r "$out/screens" "$out/screens-of/screens"

fail() { echo "studio_render: $1" >&2; exit 1; }

# Name, camera, objects (/those in view), forms and pictures missing, then the largest mean
# difference with Rustudio 0.11.5, in hundredths of a level out of 255, and
# options: with --ranked each grain is the one of Rustudio. The
# reference pictures were made once from the same invented places. The one of
# `blast` used our made-up pictures in place of those of Studio.
subjects="forms 0,18,34,0,-22 11 0 60
textures 0,20,34,0,-26 34 0 95
materials 0,26,34,0,-35 46 0 120
light 0,20,32,0,-25 12 0 80
sky 0,10,26,0,-6 6 0 135
shadows 0,24,36,0,-30 12 0 60
fog 0,14,40,0,-8 17 0 50
atmosphere 0,14,40,0,-8 17 0 50
colors 0,14,40,0,-8 18 0 60
water 0,18,34,0,-22 18 0 170
unions 0,18,34,0,-22 6 0 60
screens 0,12,26,0,-16 8 0 80
far 0,14,40,0,-8 31 0 60
terrain 0,60,110,0,-30 14 0 160
marks 3,13,26,6,-16 12 0 80
effects 0,18,34,0,-22 4 0 110
blast 0,14,44,0,-10 3 0 50 --ranked --time 0.251
particles 0,16,26,0,-32 16 0 70 --ranked --time 3.001
blur 0,12,42,0,-12 26 0 50
rays -34,4,4,262,14 26/21 0 50
focus 0,12,42,0,-12 26 0 60
focus-weak 0,12,42,0,-12 26 0 60
played 0,9,24,0,-15 4 0 60 --ranked --time 0 --steps 0.016666667 --moves $out/played"

draw() { "$build/render-bin" --flat "$out/$1.rbxl" --camera "$2" --size 480x270 --screens "$out/screens-of/$1" ${4:-} -o "$out/$3.png" >"$out/$3.txt" 2>&1 || { cat "$out/$3.txt" >&2; return 1; }; }

# The line of a picture: nothing but these words, and the device after them when OpenGL
# drew: a card, or the processor through a driver that says its name.
count='[0-9]+' opengl='gpu|llvmpipe|softpipe|SwiftShader|logiciel'
told() { [[ "$1" =~ ^objects=$2\ drawn=($3)\ triangles=($count)\ calls=($count)\ engine=(cpu\ missing=$4|($opengl)\ missing=$4\ device=[^\ ]+)$5$ ]]; }

one() {
    local name=$1 camera=$2 objects=$3 missing=$4 limit=$5 more=$6 said gap
    draw "$name" "$camera" "$name" "$more" || return 1
    draw "$name" "$camera" "$name-again" "$more" || return 1
    draw "$name" "$camera" "$name-late" "$more --late" || return 1
    cmp "$out/$name.png" "$out/$name-late.png" || { echo "studio_render: $name: files that come late give another picture" >&2; return 1; }
    cmp -s "$out/$name.png" "$out/$name-again.png" || { echo "$name: two pictures of the same place differ" >&2; return 1; }
    said="$(cat "$out/$name.txt")"
    told "$said" "${objects%/*}" "${objects#*/}" "$missing" "" || { echo "$name: $said" >&2; return 1; }
    gap="$("$build/scenes-bin" compare "$out/$name.png" "$root/tests/render/rustudio/$name.png")"
    [[ "$gap" =~ ^mean=([0-9]+)\.([0-9][0-9]) ]] || return 1
    echo "$name: $gap"
    (( 10#${BASH_REMATCH[1]}${BASH_REMATCH[2]} <= limit )) || { echo "$name: too far from Rustudio (limit 0.01 x $limit)" >&2; return 1; }
}

jobs=()
while read -r name camera objects missing limit more; do
    one "$name" "$camera" "$objects" "$missing" "$limit" "$more" & jobs+=($!)
    (( ${#jobs[@]} % 2 )) || wait "${jobs[-2]}" "${jobs[-1]}" || fail "a picture is wrong"
done <<< "$subjects"
for job in "${jobs[@]}"; do wait "$job" || fail "a picture is wrong"; done

# The pictures of Rustudio were made without those of Roblox: `--flat` leaves ours
# out too. looks_tests.blood draws them, before and after.
# The same places by the processor and by the card: engines_tests.blood.
if [[ "${1:-}" != --processor ]]; then
while read -r name camera objects missing limit more; do
    echo "$name $limit $out/$name.rbxl --camera $camera --size 480x270 --screens $out/screens-of/$name --flat $more" | tr -s ' ' | sed 's/ $//'
done <<< "$subjects" > "$out/engines"
(cd "$build/src" && RENDER_TEST_BUILD="$build" blood test scenes --timeout 170 >&2) || fail "the two engines differ"
(cd "$build/src" && RENDER_TEST_BUILD="$build" blood test render_cli -k looks --timeout 170 >&2) || fail "materials, trusses, old effects or boards"
fi

# The comparison sees a change: another place is far.
gap="$("$build/scenes-bin" compare "$out/forms.png" "$root/tests/render/rustudio/sky.png")"
[[ ! "$gap" =~ ^mean=[0-3]\. ]] || fail "the comparison does not see two different places: $gap"

# Without the forms and pictures, boxes stand for them and the numbers are counted.
said="$(BLOODSTUDIO_ASSETS="$out/nothing" "$build/render-bin" --flat "$out/textures.rbxl" --camera 0,20,34,0,-26 --size 480x270 -o "$out/bare.png")"
[[ "$said" =~ missing=[1-9] ]] || fail "missing pictures are not counted: $said"
! cmp -s "$out/bare.png" "$out/textures.png" || fail "missing pictures change nothing"

# Particles live with the time asked.
"$build/render-bin" --flat "$out/effects.rbxl" --camera 0,18,34,0,-22 --size 480x270 --time 0 -o "$out/effects-0.png" >/dev/null
! cmp -s "$out/effects-0.png" "$out/effects.png" || fail "particles do not move"

# The same ground seen from inside its lake, then with waves that move.
"$build/render-bin" --flat "$out/terrain.rbxl" --camera 8,2,30,0,5 --size 480x270 -o "$out/under.png" >/dev/null
gap="$("$build/scenes-bin" compare "$out/under.png" "$root/tests/render/rustudio/terrain-under.png")"
echo "under water: $gap"
[[ "$gap" =~ ^mean=[01]\. ]] || fail "under water: too far from Rustudio"
for time in 0 1; do "$build/render-bin" --flat "$out/waves.rbxl" --camera 0,60,110,0,-30 --size 480x270 --time $time -o "$out/waves-$time.png" >/dev/null; done
! cmp -s "$out/waves-0.png" "$out/waves-1.png" || fail "waves do not move"

# Far blocks of a large ground use fewer triangles and stay close to the full ones.
mkdir -p "$out/land" && "$build/scenes-bin" "$out/land" land 8
land() { "$build/render-bin" --flat "$out/land/land.rbxl" --camera "$1" --size 480x270 -o "$out/land.png"; }
far="$(land 0,900,1600,0,-30)"
echo "land: $far"
# In full, these blocks hold 505000 triangles.
[[ "$far" =~ ^objects=279\ drawn=279\ triangles=([0-9]+) ]] && (( BASH_REMATCH[1] < 170000 )) || fail "far blocks are not coarser: $far"
land 0,120,0,30,-15 >/dev/null
gap="$("$build/scenes-bin" compare "$out/land.png" "$root/tests/render/rustudio/land.png")"
echo "land: $gap"
[[ "$gap" =~ ^mean=[01]\. ]] || fail "land: too far from Rustudio"

# What a script changes in the sky gives the picture of a file saved that way.
for name in blur rays focus; do
    from=blur && [[ "$name" != blur ]] || from=focus
    camera="$(awk -v n="$name" '$1 == n { print $2 }' <<< "$subjects")"
    "$build/render-bin" --flat "$out/$from.rbxl" --camera "$camera" --size 480x270 --moves "$out/$name-told" -o "$out/$name-told.png" >/dev/null
    cmp "$out/$name.png" "$out/$name-told.png" || fail "$name: changed by a script, it gives another picture"
done
echo "sky from scripts: same pictures"

# A light made, changed and put out by a script shows at the next picture, as
# if it had always been so.
here="$(sed -n 's/^kept=//p' "$out/light-part")"
lamp() { printf 'fx\t9001\tPointLight\t%s\tBrightness=%s\tRange=%s\tColor=%s\tShadows=true\n' "$here" "$1" "$2" "$3"; }
{ lamp 2 20 "1 0 0"; echo; lamp 3 30 "0.2 0.4 1"; } > "$out/lamp-moved"
lamp 3 30 "0.2 0.4 1" > "$out/lamp-made"
{ lamp 3 30 "0.2 0.4 1"; echo; printf 'gone\t9001\n'; } > "$out/lamp-gone"
for name in moved made gone; do
    "$build/render-bin" --flat "$out/light.rbxl" --camera 0,20,32,0,-25 --size 480x270 --moves "$out/lamp-$name" -o "$out/lamp-$name.png" >/dev/null
done
gap="$("$build/scenes-bin" compare "$out/lamp-moved.png" "$out/lamp-made.png")"
[[ "$gap" == "mean=0.0"[0-2]" "*"over32=0.00%" ]] || fail "a light changed by a script: $gap"
gap="$("$build/scenes-bin" compare "$out/lamp-gone.png" "$out/light.png")"
[[ "$gap" == "mean=0.0"[0-2]" "*"over32=0.00%" ]] || fail "a light put out by a script: $gap"
gap="$("$build/scenes-bin" compare "$out/lamp-made.png" "$out/light.png")"
[[ "$gap" != "mean=0."* ]] || fail "a light made by a script shows nothing: $gap"
echo "lights from scripts: at once"

# A material changed between two pictures gives what it gives from the start.
printf 'look\t%s\t288\t0\n' "$here" > "$out/look-first"
{ echo; cat "$out/look-first"; } > "$out/look-then"
for name in first then; do
    "$build/render-bin" --flat "$out/light.rbxl" --camera 0,20,32,0,-25 --size 480x270 --moves "$out/look-$name" -o "$out/look-$name.png" >/dev/null
done
cmp "$out/look-first.png" "$out/look-then.png" || fail "a material changed by a script, later: another picture"
! cmp -s "$out/look-first.png" "$out/light.png" || fail "a material changed by a script shows nothing"
echo "materials from scripts: at once"

# The quick way draws the same objects at the same place, and never by default.
"$build/render-bin" --flat "$out/forms.rbxl" --camera 0,18,34,0,-22 --size 480x270 --quick yes -o "$out/quick.png" >/dev/null
gap="$("$build/scenes-bin" compare "$out/quick.png" "$out/forms.png")"
echo "quick: $gap"
[[ "$gap" =~ ^mean=[0-4]\. ]] || fail "the quick picture is too far from the usual one"
! cmp -s "$out/quick.png" "$out/forms.png" || fail "the quick way changes nothing"

"$build/render-bin" --flat "$out/forms.rbxl" --camera 0,18,34,0,-22 --size 480x270 --share 0.5 -o "$out/small.png" >/dev/null
gap="$("$build/scenes-bin" compare "$out/small.png" "$out/forms.png")"
echo "half size: $gap"
[[ "$gap" =~ ^mean=[0-3]\. ]] || fail "the enlarged picture is too far from the usual one"

# A running game: moved twice is the same as moved once, and gone leaves nothing.
box='4\t6\t4\t255\t120\t0\t30\t0\t1\t10\t0'
printf "part\\t90001\\t0\\t4\\t10\\t$box\\n" > "$out/once"
printf "part\\t90001\\t-9\\t4\\t0\\t2\\t2\\t2\\t0\\t0\\t0\\t0\\t0\\t1\\t0\\t0\\npart\\t90001\\t0\\t4\\t10\\t$box\\n" > "$out/twice"
printf "part\\t90001\\t0\\t4\\t10\\t$box\\ngone\\t90001\\n" > "$out/gone"
for moves in once twice gone; do
    "$build/render-bin" --flat "$out/forms.rbxl" --camera 0,18,34,0,-22 --size 480x270 --moves "$out/$moves" -o "$out/moves-$moves.png" >/dev/null
done
! cmp -s "$out/moves-once.png" "$out/forms.png" || fail "a new part is not drawn"
cmp "$out/moves-once.png" "$out/moves-twice.png" || fail "a part moved twice is elsewhere"
cmp "$out/moves-gone.png" "$out/forms.png" || fail "a part that is gone is still there"

# A form told by a script is the one a file would give, and a ball stays round.
printf "form\\t90001\\t0\\npart\\t90001\\t0\\t4\\t10\\t4\\t6\\t4\\t255\\t120\\t0\\t0\\t0\\t1\\t0\\t0\\n" > "$out/ball"
printf "part\\t90001\\t0\\t4\\t10\\t4\\t4\\t4\\t255\\t120\\t0\\t0\\t0\\t1\\t0\\t0\\n\\nform\\t90001\\t0\\n" > "$out/ball-later"
for moves in ball ball-later; do "$build/render-bin" --flat "$out/forms.rbxl" --camera 0,18,34,0,-22 --size 480x270 --moves "$out/$moves" -o "$out/moves-$moves.png" >/dev/null; done
cmp "$out/moves-ball.png" "$out/moves-ball-later.png" || fail "a ball told by a script is not round, or is another one when told later"
! cmp -s "$out/moves-ball.png" "$out/moves-once.png" || fail "a ball told by a script is a box"

# A model kept in ReplicatedStorage is not seen, then a copy of it is.
store() { "$build/render-bin" --flat "$out/forms.rbxl" --camera 0,18,34,0,-22 --size 480x270 --store "$@" >/dev/null; }
printf "copy\\t$(cat "$out/kept")\\t90003\\npart\\t90003\\t0\\t6\\t8\\t4\\t4\\t4\\t255\\t255\\t255\\t0\\t0\\t1\\t0\\t0\\n" > "$out/copied"
store -o "$out/kept.png"
cmp "$out/kept.png" "$out/forms.png" || fail "a model in storage is seen"
store --moves "$out/copied" -o "$out/copied.png"
! cmp -s "$out/copied.png" "$out/forms.png" || fail "a copy of a model in storage is not drawn"

# Shadows are drawn again only where something moved: it must not show. Lines
# after an empty line come after a picture was drawn.
shadow() { "$build/render-bin" --flat "$out/shadows.rbxl" --camera 0,24,36,0,-30 --size 480x270 --moves "$1" -o "$2" >/dev/null; }
printf "part\\t90001\\t0\\t9\\t4\\t$box\\n" > "$out/there"
printf "part\\t90001\\t-14\\t7\\t2\\t$box\\n\\npart\\t90001\\t6\\t9\\t-3\\t$box\\n\\npart\\t90001\\t0\\t9\\t4\\t$box\\n" > "$out/walk"
printf "part\\t90001\\t-14\\t7\\t2\\t$box\\n\\npart\\t90001\\t6\\t9\\t-3\\t$box\\n\\ngone\\t90001\\n" > "$out/left"
for moves in there walk left; do shadow "$out/$moves" "$out/moves-$moves.png"; done
! cmp -s "$out/moves-there.png" "$out/shadows.png" || fail "a new part throws nothing"
cmp "$out/moves-there.png" "$out/moves-walk.png" || fail "a part that walked leaves shadows behind"
cmp "$out/moves-left.png" "$out/shadows.png" || fail "a part that left keeps its shadow"

# A line hides a screen, brings it back with its picture, or adds nothing as
# long as there is no picture.
hang() { printf "$1" > "$out/lines"; "$build/render-bin" --flat "$out/screens.rbxl" --camera 0,12,26,0,-16 --size 480x270 --screens "$out/screens" --moves "$out/lines" -o "$2" >/dev/null; }
gui="$(basename "$(ls "$out"/screens/*.png | sort -V | head -1)" .png)"
hang "unscreen\\t$gui\\n" "$out/hang-gone.png"
hang "unscreen\\t$gui\\n\\nscreen\\t$gui\\t$((gui - 1))\\t2\\t0\\t0\\t1\\t0\\t800\\t600\\nscreen\\t90002\\t$((gui - 1))\\t2\\t1\\t0\\t1\\t0\\t800\\t600\\n" "$out/hang-back.png"
! cmp -s "$out/hang-gone.png" "$out/screens.png" || fail "a hidden screen is still there"
cmp "$out/hang-back.png" "$out/screens.png" || fail "a screen that came back is another one"

# A line changes a highlight, another removes it, and they are in the quick picture too.
glow() { printf "$1" > "$out/lines"; "$build/render-bin" --flat "$out/forms.rbxl" --camera 0,18,34,0,-22 --size 480x270 --moves "$out/lines" "${@:3}" -o "$2" >/dev/null; }
part="part\\t90001\\t0\\t4\\t10\\t$box\\n" mark='mark\t90002\t1\t255\t0\t0\t1\t255\t255\t255\t1\t90001\n'
glow "$part" "$out/glow-none.png"
glow "$part$mark" "$out/glow.png"
glow "$part$mark\\nunmark\\t90002\\n" "$out/glow-off.png"
! cmp -s "$out/glow.png" "$out/glow-none.png" || fail "a highlight of a running game is not drawn"
cmp "$out/glow-off.png" "$out/glow-none.png" || fail "a removed highlight is still there"
for share in 1 0.5; do
    "$build/render-bin" --flat "$out/marks.rbxl" --camera 3,13,26,6,-16 --size 480x270 --quick yes --share $share -o "$out/marks-quick.png" >/dev/null
    gap="$("$build/scenes-bin" compare "$out/marks-quick.png" "$out/marks.png")"
    echo "quick highlights, size x $share: $gap"
    [[ "$gap" =~ ^mean=[0-4]\. ]] || fail "highlights are elsewhere in the quick picture"
done

# Bad orders are refused without a picture.
for bad in "--camera 1,2" "--size 0x10" "--time -1" "--unknown 1"; do
    # shellcheck disable=SC2086
    ! "$build/render-bin" --flat "$out/forms.rbxl" $bad -o "$out/bad.png" 2>/dev/null || fail "accepted: $bad"
done
[[ ! -e "$out/bad.png" ]] || fail "a refused order made a picture"

# A large place, a small one here so that the test stays short.
"$build/scenes-bin" "$out/big" big 1000 10 16 3.00
cp "$out"/assets/9* "$out/big/assets/" && "$build/scenes-bin" "$out/big" big 1000 10 16 3.00
said="$(BLOODSTUDIO_ASSETS="$out/big/assets" "$build/render-bin" --flat "$out/big/big.rbxl" --camera 0,60,150,0,-25 --size 480x270 --speed 3 -o "$out/big.png")"
echo "big: $said"
told "$said" 1001 "$count" 0 "\\ .*" || fail "$said"
(( BASH_REMATCH[1] > 500 && BASH_REMATCH[3] < 200 )) || fail "forms are not grouped: $said"
[[ "${BLOODSTUDIO_ENGINE:-}" != cpu || "$said" == *" engine=cpu "* ]] || fail "another engine drew: $said"
[[ "${1:-}" != --processor ]] || { echo "studio_render: ok with the processor"; exit 0; }
bash "$0" --processor
echo "studio_render: ok"
