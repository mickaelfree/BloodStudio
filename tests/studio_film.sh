#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# studio film on three games: Coin Rush, a mine made from a fiche, a course over
# the void. Small pictures; nothing here can reach Roblox or the network.
# With a folder as argument, the films are kept there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
bash "$root/tools/build-tools.sh" film >&2
for tool in studio bloodstudio-film bloodstudio-luau bloodstudio-audio bloodstudio-clip; do
    [[ -x "$build/$tool" ]] || { echo "$tool is missing: run make game-tools first" >&2; exit 2; }
done
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
fail() { echo "studio_film: $1" >&2; exit 1; }
film() { "$build/studio" film "$@"; }
# field NAME: the text or number of that name in the answer.
field() { sed -E -n "s/.*\"$1\":\"?([^\",}]*).*/\1/p"; }
count() { { grep -o -- "$1" || true; } | wc -l; }
# ffmpeg is a witness, never needed: without it the pictures are still counted.
witness=0; if command -v ffmpeg >/dev/null && command -v ffprobe >/dev/null; then witness=1; fi
# film_is FILE WIDTH HEIGHT PICTURES: the film holds them all, and another reader agrees.
film_is() {
    local size
    size="$("$build/bloodstudio-clip" --read "$1" | wc -c)"
    [[ "$size" == $(($2 * $3 * 3 * $4)) ]] || return 1
    (( witness )) || return 0
    [[ "$(ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames -of csv=p=0 "$1" | tr '\n' ' ')" == "h264,$2,$3,$4 aac"* ]]
}
# png_is FILE WIDTH HEIGHT
png_is() { [[ "$(od -An -tx1 -N8 -j16 "$1" | tr -d ' \n')" == "$(printf '%08x%08x' "$2" "$3")" ]]; }

cp -r "$root/games/CoinRush" "$tmp/Coin"
mkdir -p "$tmp/Coin/films"
cp "$root/studio/film/exemples/CoinRush.film" "$tmp/Coin/films/Bande.film"

# What another program sees and hears.
seen() {
    # Every second is another picture, and none is black in the middle.
    local hashes
    hashes="$(ffmpeg -v error -ss 1 -t 13 -i "$1" -vf fps=1 -f framehash - | grep -v '^#' | awk -F, '{print $NF}' | sort -u | wc -l)"
    (( hashes >= 12 )) || fail "the film does not move: $hashes pictures"
    [[ -z "$(ffmpeg -hide_banner -ss 1 -t 13 -i "$1" -vf blackdetect=d=0.1 -f null - 2>&1 | grep black_start)" ]] || fail "black in the film"
    # As loud as the other videos of the players.
    local loud
    loud="$(ffmpeg -hide_banner -i "$1" -af ebur128 -f null - 2>&1 | awk '/I:/{v=$2} END{print int(-v)}')"
    (( loud >= 12 && loud <= 16 )) || fail "loudness: -$loud LUFS"
}

coin() {
    local said again
    said="$(film "$tmp/Coin" Bande --rapide)" || fail "Coin Rush: $said"
    [[ "$said" == '{"ok":true'* && "$(field secondes <<< "$said")" ]] || fail "$said"
    local out="$tmp/Coin/build/films/Bande-rapide.mp4"
    film_is "$out" 960 540 450 || fail "not fifteen seconds of 960x540"
    [[ "$(count '"ms_par_image"' <<< "$said")" == 5 ]] || fail "no time for each take: $said"
    if (( witness )); then seen "$out"; else echo "NOT TESTED: ffmpeg is not here to look at the film and to measure its loudness"; fi
    # Everything made again: the same film, byte for byte.
    again="$(film "$tmp/Coin" Bande --rapide --refaire)"
    [[ "$(field sha256 <<< "$again")" == "$(field sha256 <<< "$said")" ]] || fail "two films of the same plan differ"
    # Another title: no take is made again.
    sed -i 's/^texte GAGNE.*/texte TOP/' "$tmp/Coin/films/Bande.film"
    again="$(film "$tmp/Coin" Bande --rapide)"
    [[ "$(count '"reprise":true' <<< "$again")" == 5 && "$(field sha256 <<< "$again")" != "$(field sha256 <<< "$said")" ]] || fail "a title made takes again: $again"
    # A broken take says its line; the four others stay, and so does the film.
    local before after code=0
    before="$(sha256sum < "$out")"
    sed 's/^suivre Leo/suivre Zoe/' "$tmp/Coin/films/Bande.film" > "$tmp/broken" && cp "$tmp/broken" "$tmp/Coin/films/Bande.film"
    again="$(film "$tmp/Coin" Bande --rapide)" || code=$?
    after="$(sha256sum < "$out")"
    [[ $code == 2 && "$again" == *'Rival (ligne '*Zoe* && "$(count '"reprise":true' <<< "$again")" == 4 && "$before" == "$after" ]] || fail "a broken take: $code $again"
    sed -i 's/^suivre Zoe/suivre Leo/' "$tmp/Coin/films/Bande.film"
    again="$(film "$tmp/Coin" Bande --rapide)"
    [[ "$(count '"reprise":true' <<< "$again")" == 5 ]] || fail "$again"
    echo "coin rush: 15 s, same bytes twice, only what changed is made again"
}

tall() {
    cp -r "$root/games/CoinRush" "$tmp/Tall"
    mkdir -p "$tmp/Tall/films"
    printf 'titre COIN RUSH\nimages 24\nprise A 1\npartie Win\ndebut 1\ntexte RAMASSE TOUTES LES PIÈCES\nprise B 1.5\npartie Win\ndebut 5\ncamera face\neffet fondu\nlogo oui\nappel JOUE\n' > "$tmp/Tall/films/Court.film"
    local said
    said="$(film "$tmp/Tall" Court --vertical --rapide)" || fail "$said"
    film_is "$tmp/Tall/build/films/Court-vertical-rapide.mp4" 540 960 60 || fail "vertical"
    said="$(film "$tmp/Tall" Court --still 0.8 --vertical --rapide)" || fail "$said"
    png_is "$tmp/Tall/$(field image <<< "$said")" 540 960 || fail "still: $said"
    # A montage program that stops: the film is made all the same, and says why.
    printf '#!/bin/sh\necho "no graphics here" >&2\nexit 1\n' > "$tmp/bad-montage" && chmod +x "$tmp/bad-montage"
    said="$(BLOODSTUDIO_MONTAGE="$tmp/bad-montage" film "$tmp/Tall" Court)" || fail "$said"
    [[ "$(field montage <<< "$said")" == studio && "$said" == *"no graphics here"* ]] || fail "without Bloodshot: $said"
    film_is "$tmp/Tall/build/films/Court.mp4" 1920 1080 60 || fail "full size"
    echo "vertical, one picture, full size, and Bloodshot that fails: ok"
    if [[ -x "$build/bloodstudio-montage" ]]; then
        said="$(film "$tmp/Tall" Court)" || fail "$said"
        [[ "$(field montage <<< "$said")" == bloodshot ]] || fail "Bloodshot is here but did not make the film: $said"
        # Its film comes from its own ffmpeg: only that one reads it.
        [[ "$(ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames -of csv=p=0 "$tmp/Tall/build/films/Court.mp4" | tr '\n' ' ')" == "h264,1920,1080,60 aac"* ]] || fail "Bloodshot"
        echo "Bloodshot: ok"
    else
        echo "NOT TESTED: Bloodshot is not on this machine (bash studio/film/bloodshot/construire.sh --paquets)"
    fi
}

mine() {
    "$build/studio" game "$root/tests/game/RoyaumeMine.fiche" "$tmp/Mine" >/dev/null || fail "the fiche makes no game"
    local said
    said="$(film "$tmp/Mine" --modele simulateur)" || fail "$said"
    said="$(film "$tmp/Mine" Bande --rapide)" || fail "mine: $said"
    grep -q 'interface oui' "$tmp/Mine/films/Bande.film" || fail "the model of a simulator shows no shop"
    ! film "$tmp/Mine" --modele simulateur >/dev/null || fail "a plan was written over"
    echo "a game from a fiche: plan and film without writing a line"
}

course() {
    "$build/studio" new "$tmp/Piste" >/dev/null
    rm "$tmp/Piste/maps/Forest.place"
    printf 'add Depart 0 0 0 14 1 14\nspawn Start 0 0.8 3 6 0.6 6\nadd Dalle1 0 0 -15 8 1 8\nadd Dalle2 5 1 -28 8 1 8\nadd Dalle3 -2 2 -41 8 1 8\nadd Dalle4 4 4 -54 8 1 8\nadd Arrivee 0 4 -68 16 1 14\n' > "$tmp/Piste/maps/Arena.scene"
    printf 'join Ana\ntouch Ana Dalle1\ntouch Ana Dalle2\ntouch Ana Dalle3\ntouch Ana Dalle4\ntouch Ana Arrivee\nexpect-part Arrivee\n' > "$tmp/Piste/play/Win.play"
    local said
    said="$(film "$tmp/Piste" --partie Win)" || fail "$said"
    # Sixty eight studs at sixteen a second. A fall would take eight seconds more.
    [[ "$(field secondes <<< "$said")" =~ ^[4-7]\. ]] || fail "the player falls between two platforms: $said"
    for kind in course combat; do
        said="$(film "$tmp/Piste" --modele $kind "M$kind")" || fail "$said"
    done
    said="$(film "$tmp/Piste" Mcourse --rapide)" || fail "$said"
    echo "a course: every jump lands"
}

refused() {
    cp -r "$root/games/CoinRush" "$tmp/Bad"
    rm -rf "$tmp/Bad/films"
    mkdir -p "$tmp/Bad/films"
    printf 'prise A 2\npartie Win\ncamera lune\n' > "$tmp/Bad/films/Lune.film"
    printf 'prise A 2\npartie Win\nvise Rien\n' > "$tmp/Bad/films/Vise.film"
    local said
    while IFS='|' read -r words why; do
        # shellcheck disable=SC2086
        ! said="$(film "$tmp/Bad" $words)" || fail "accepted: $words"
        [[ "$said" == '{"ok":false,"error":"'*"$why"* ]] || fail "$words: not the reason expected ($why): $said"
    done <<< "Lune|ligne 3 : camera est un de ces mots
Vise --rapide|rien ne porte ce nom
Absent|Plans de ce jeu : Lune, Vise
../x|le nom d'un plan
Lune --still|--still attend une valeur
--modele opera|simulateur, combat, course
--partie Rien|play/Rien.play n'existe pas"
    ! said="$(film "$tmp/nowhere" x)" || fail "a folder that is no game"
    ! ls "$tmp/Bad/build/films/"*.mp4 2>/dev/null || fail "a refused plan made a film"
    echo "mistakes: refused, with a reason"
}

jobs=()
for part in coin tall mine course refused; do "$part" & jobs+=($!); done
bad=0
for job in "${jobs[@]}"; do wait "$job" || bad=1; done
if [[ -n "${1:-}" ]]; then
    mkdir -p "$1"
    for game in Coin Tall Mine Piste; do for f in "$tmp/$game"/build/films/*.mp4; do [[ -f "$f" ]] && cp "$f" "$1/$game-$(basename "$f")"; done; done
fi
(( bad == 0 )) || exit 1
echo "studio_film: ok"
