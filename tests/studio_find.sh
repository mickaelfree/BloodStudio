#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# `studio find`: everything that the repository holds is found by its name, in
# French and in English, and enters a game that still builds. A kit, a model, a
# screen, a movement and a sound added to a copy of the repository are found
# by the same program. With an argument, the pages of pictures go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$root/build/tools:$HOME/.blood-studio/bin:$PATH"
build="$root/build"
studio="$build/studio"
[[ -x "$studio" && -x "$build/styles" && -x "$build/bloodstudio-audio" && -x "$build/sculta-blood" ]] || { echo "build/studio is missing: run make game-tools" >&2; exit 1; }
bash "$root/tools/build-tools.sh" find >/dev/null 2>&1 || { echo "studio find does not build" >&2; exit 1; }
pages=""
[[ $# -eq 0 ]] || { mkdir -p "$1"; pages="$(cd "$1" && pwd)"; }
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
stop() { echo "FAIL $1" >&2; test ! -f "${2:-}" || cut -c1-2500 "$2" >&2; exit 1; }
sum() { (cd "$1" && find . -path ./build -prune -o -type f -print0 | sort -z | xargs -0 sha256sum); }
# first WORDS KIND NAME: the first choice, in words as people write them.
first() {
  "$studio" find "$1" >"$tmp/first" || stop "nothing for: $1" "$tmp/first"
  sed -n 2p "$tmp/first" | grep -q "^{\"name\":\"$3\",\"kind\":\"$2\"," || stop "the first choice for « $1 » is not $2 $3" "$tmp/first"
  [[ $(grep -c '^{"name"' "$tmp/first") -le 8 ]] || stop "more than eight choices for $1"
}
refused() { # WHAT WORDS…: says no, and leaves the game as it was
  local want="$1" game="$2" code=0; shift 2
  sum "$game" >"$tmp/before"
  "$studio" find "$@" --add "$game" >"$tmp/said" || code=$?
  [[ $code -eq 2 ]] && grep -q -- "$want" "$tmp/said" || stop "expected a refusal: $want" "$tmp/said"
  sum "$game" | cmp -s - "$tmp/before" || stop "a refusal changed the game: $*"
}

# 1. Everything there is, compared with the files themselves.
"$studio" find --list >"$tmp/list" || stop "the list" "$tmp/list"
"$studio" find --list | cmp -s - "$tmp/list" || stop "two lists are not the same"
grep -q '"missing"' "$tmp/list" && stop "a part of the repository was not read" "$tmp/list"
has() { grep -q "^{\"name\":\"$2\",\"kind\":\"$1\",.*\"source\":\"$3" "$tmp/list" || stop "the list forgets $1 $2 of $3"; }
cd "$root"
for f in kits/*/kit.txt; do k="${f#kits/}"; has kit "${k%/kit.txt}" kits/; done
for f in examples/*.sculta examples/models/*.sculta games/*/models/*.sculta swarm/essais/*/models/*.sculta; do n="${f##*/}"; has modèle "${n%.sculta}" "$f"; done
for f in kits/*/anims/*.anim; do n="${f##*/}"; has animation "${n%.anim}" "$f"; done
for f in $(grep -oh 'Decor_[A-Za-z]*" =>' studio/game/shapes.blood | cut -d'"' -f1); do has modèle "$f" studio/game; done
for f in styles-jeu/*/style.txt; do s="${f%/style.txt}"; while read -r _ word _; do grep -q "\"command\":\"studio ui JEU ${s##*/} $word\"" "$tmp/list" || stop "the list forgets the screen $word of $s"; done < <(grep '^screen ' "$f"); done
while IFS=$'\t' read -r name _; do has son "$name" studio/audio; done < <("$build/bloodstudio-audio" list)
for f in kits/attaques/code/shared/Attaque[A-Z]*.blood; do n="$(basename "$f" .blood)"; n="${n#Attaque}"; has attaque "${n,}" "$f"; done
for f in studio/texture/matieres/*.texture; do has matière "$(basename "$f" .texture)" "$f"; done
for f in studio/world/exemples/*.world; do has carte "$(basename "$f" .world)" "$f"; done
for f in assets/originaux/modeles/*.sculta; do has modèle "$(basename "$f" .sculta)" "$f"; done
for f in assets/originaux/pixels/*.pixel; do has pixel "$(basename "$f" .pixel)" "$f"; done
for f in kits/*/pixels/*.pixel; do has pixel "$(basename "$f" .pixel)" "$f"; done
for n in $("$studio" pixel recettes | sed -n 's/.*"nom":"\([^"]*\)","dit".*/\1/p'); do has pixel "$n" studio/pixel; done
for n in $(sed -n 's/^ *name: "\([a-z]*\)", about:.*/\1/p' studio/theme/styles.blood); do has thème "$n" studio/theme; done
# What has no license is said, and `--libre` gives exactly the others.
"$studio" find --list --libre >"$tmp/free" || stop "--libre" "$tmp/free"
cmp -s <(grep '^{"name"' "$tmp/list" | grep -v '"license":"à vérifier"' | sed 's/,$//') <(grep '^{"name"' "$tmp/free" | sed 's/,$//') || stop "--libre gives something else" "$tmp/free"
grep -q '"sans_licence"' "$tmp/list" && ! grep -q '"sans_licence"' "$tmp/free" || stop "the missing licenses are not said"
"$studio" find épée --libre | grep -q '"license":"à vérifier"' && stop "--libre gives a thing without a license"

# 2. The request of each thing gives this thing alone.
sed -n 's/.*"ask":"\([^"]*\)"}.*/\1/p' "$tmp/list" >"$tmp/asks"
[[ $(wc -l <"$tmp/asks") -eq $(grep -c '^{"name"' "$tmp/list") ]] || stop "a thing has no request"
[[ -z $(sort "$tmp/asks" | uniq -d) ]] || stop "two things have the same request: $(sort "$tmp/asks" | uniq -d)"
while read -r ask; do "$studio" find $ask | head -1 | grep -q '"found":1,' || stop "« $ask » gives something else"; done <"$tmp/asks"

# 3. French, English, accents, capitals and small mistakes.
for w in épée epee ÉPÉE sword swrod épéé; do first "$w" modèle Epee; done
for w in arbre tree arbres; do first "$w" modèle "$([[ $w == tree ]] && echo Tree || echo Arbre)"; done
for w in coffre chest trésor treasure cofre; do first "$w" modèle Coffre; done
for w in boutique shop magasin botique; do first "$w" kit boutique; done
for w in "son d'épée" "sword sound"; do first "$w" son lame_charge; done
first "an arrow attack" attaque fleche
first "je veux une boule violette" attaque orbe
first "effet flamme bleue" effet flamme_bleu
first "inventaire pirate" écran inventaire
first "coup de pied" animation pied
first "punch" animation poings
first "footstep wood" son pas_bois
first "battle music" musique battle
first "sauvegarde" kit sauvegarde
first "rocket" modèle Decor_Fusee
first "minerai" modèle Ore

# 4. Nothing is invented.
for w in hélicoptère "modèle hélicoptère" "sound of a helicopter" zzzz "'; rm -rf /" "%s"; do
  code=0; "$studio" find "$w" >"$tmp/said" || code=$?
  [[ $code -eq 2 ]] && grep -q '"ok":false,"error":"rien' "$tmp/said" && ! grep -q '"choices"' "$tmp/said" || stop "« $w » should give nothing" "$tmp/said"
done
code=0; "$studio" find boutade >"$tmp/said" || code=$?
grep -q '"near":\[.*"boutique"' "$tmp/said" || stop "no close word" "$tmp/said"

# 5. Each way to enter a game: it builds, and the second time changes nothing.
new() { "$studio" new "$1" >/dev/null || stop "studio new"; }
put() { # GAME WORDS…
  local game="$1"; shift
  "$studio" find "$@" --add "$game" >"$game.said" || stop "add $*" "$game.said"
  sum "$game" >"$game.once"
  "$studio" find "$@" --add "$game" >"$game.said" || stop "add $* again" "$game.said"
  grep -q '"files":\[\]' "$game.said" || stop "the second time adds files: $*" "$game.said"
  sum "$game" | cmp -s - "$game.once" || stop "the second time changes the game: $*"
}
built() { # GAME: same bytes twice, and its plays pass
  "$studio" build "$1" >"$1.said" || stop "$1 does not build" "$1.said"
  cp "$1/build/$(basename "$1").rbxlx" "$1.first"
  "$studio" build "$1" >/dev/null && cmp -s "$1.first" "$1/build/$(basename "$1").rbxlx" || stop "$1 is not the same twice"
  "$studio" play "$1" >"$1.said" || stop "the plays of $1" "$1.said"
}
mixed() {
  local g="$tmp/Mixed"; new "$g"
  put "$g" épée; put "$g" modele pistolet; put "$g" attaque lame; put "$g" ecran bonbon boutique
  # The next screen takes the style of the game.
  put "$g" ecran inventaire; grep -q '^Sac bonbon$' "$g/studio.ecrans" || stop "another style for the second screen" "$g/studio.ecrans"
  put "$g" effet flamme feu; put "$g" animation epee; put "$g" musique battle
  put "$g" son lame charge; put "$g" son pas bois
  printf 'lame_charge 1\npas_bois 1\n' | cmp -s - "$g/sons.txt" || stop "sons.txt" "$g/sons.txt"
  for n in lame_charge pas_bois; do test -s "$g/build/sons/${n}_3.wav" || stop "no file for the sound $n"; done
  cmp -s "$g/models/Epee.sculta" "$root/examples/models/Epee.sculta" || stop "the model was changed"
  built "$g"
}
# Every kit that is not there yet, and a choice of sound that the owner made.
kits() {
  local g="$tmp/Kits"; new "$g"
  for f in "$root"/kits/*/kit.txt; do k="${f%/kit.txt}"; put "$g" kit "${k##*/}"; done
  echo 'orbe_eclat 3' >"$g/sons.txt"; put "$g" son orbe eclat
  [[ "$(cat "$g/sons.txt")" == 'orbe_eclat 3' ]] || stop "the owner's choice was replaced"
  built "$g"
}
# Every model, a quarter of them at a time.
models() {
  local g="$tmp/Models$1" n=0; new "$g"; rm -f "$g"/models/* "$g"/maps/*.place
  while read -r ask; do
    n=$((n + 1)); [[ $((n % 4)) -eq $1 ]] || continue
    # `modele arbre fiche`: another thing has the same name, and needs another game.
    if [[ "$ask" == *\ *\ * ]]; then
      new "$g$n"; rm -f "$g$n"/models/* "$g$n"/maps/*.place
      "$studio" find $ask --add "$g$n" >"$g.said" && "$studio" build "$g$n" >"$g.said" || stop "add $ask" "$g.said"
      continue
    fi
    "$studio" find $ask --add "$g" >"$g.said" || stop "add $ask" "$g.said"
  done < <(grep '^modele ' "$tmp/asks")
  "$studio" build "$g" >"$g.said" || stop "the game with models $1" "$g.said"
}

# 6. What it must refuse.
refusals() {
  local g="$tmp/No"; new "$g"
  local tmp="$tmp/refusals"; mkdir -p "$tmp"
  for w in modele pirate "épée zzzz" epe swrod; do refused 'pas un objet précis' "$g" "$w"; done
  refused 'rien dans le dépôt' "$g" hélicoptère
  echo 'Mine = box(1,1,1)' >"$g/models/Epee.sculta"; refused "n'est pas le même" "$g" modele epee
  rm "$g/models/Epee.sculta"; echo 'add A 0 0 0 1 1 1' >"$g/models/Epee.scene"; refused 'porte déjà ce nom' "$g" modele epee
  echo 'broken' >"$g/maps/Arena.scene"; refused 'ne se construit déjà pas' "$g" modele coffre
  mkdir "$tmp/Empty"; refused 'studio.game manque' "$tmp/Empty" épée
  for bad in "--add" "épée --add" "épée --images" "épée --other" "épée --add $g --images $tmp/x" "--list épée"; do
    code=0; "$studio" find $bad >"$tmp/said" || code=$?
    [[ $code -eq 2 ]] && grep -q '"ok":false' "$tmp/said" || stop "accepted: $bad" "$tmp/said"
  done
}

# 7. A repository of tomorrow: the same program finds what was added to it.
tomorrow() {
  local far="$tmp/far" f
  mkdir -p "$far/build" "$far/docs" "$far/examples" "$far/swarm" "$far/src"
  cp -r "$root/kits" "$root/styles-jeu" "$root/games" "$far/"
  cp -r "$root/examples/models" "$far/examples/"; cp "$root/docs/ATTAQUES.md" "$far/docs/"
  for f in studio bloodstudio-api styles bloodstudio-find sculta-blood; do cp "$build/$f" "$far/build/"; done
  (cd "$root/studio" && tar cf - --exclude=.blood --exclude=.blood-cache audio workspace.blood package.lock) | tar xf - -C "$far/src"
  sed -i 's/members: \[.*\]/members: ["audio"]/' "$far/src/workspace.blood"
  sed -i 's/^    out$/    out.push(Sound { group: "animaux", part: "hibou", words: "un hibou appelle dans la nuit", seconds: 0.4, loud: -19.0 })\n    out/' "$far/src/audio/catalog.blood"
  grep -q hibou "$far/src/audio/catalog.blood" || stop "the new sound was not written"
  (cd "$far/src" && blood build --release studio_audio.main --opt 1 -o "$far/build/bloodstudio-audio") >"$far/log" 2>&1 || stop "the sounds of tomorrow do not build" "$far/log"
  mkdir -p "$far/kits/meteo/code/shared"
  printf 'La pluie, le brouillard et un arc-en-ciel.\nset Heavy    force de la pluie\n' >"$far/kits/meteo/kit.txt"
  printf '//! luau\nnamespace meteo_settings\n\npub fn module() {\n    return Table { Heavy: 1 }\n}\n' >"$far/kits/meteo/code/shared/MeteoSettings.blood"
  printf '# Un moulin à vent, avec ses quatre ailes.\nTour = box(2,2,5,at=(0,0,2.5)) | color(0.8,0.7,0.6)\n' >"$far/examples/models/Moulin.sculta"
  sed 's/^dit .*/dit une révérence devant le public/' "$root/kits/mouvements/anims/repos.anim" >"$far/kits/mouvements/anims/salut.anim"
  cp -r "$far/styles-jeu/bonbon" "$far/styles-jeu/jungle"
  new "$far/Later"
  for line in "météo|kit|meteo" "brouillard|kit|meteo" "moulin|modèle|Moulin" "révérence|animation|salut" "hibou|son|animaux_hibou" "boutique jungle|écran|boutique"; do
    IFS='|' read -r words kind name <<<"$line"
    "$far/build/studio" find "$words" >"$far/said" || stop "tomorrow, nothing for $words" "$far/said"
    sed -n 2p "$far/said" | grep -q "^{\"name\":\"$name\",\"kind\":\"$kind\"," || stop "tomorrow, $words is not $kind $name" "$far/said"
  done
  for words in météo moulin hibou "ecran jungle boutique"; do
    "$far/build/studio" find $words --add "$far/Later" >"$far/said" || stop "tomorrow, add $words" "$far/said"
  done
  test -s "$far/Later/build/sons/animaux_hibou_1.wav" -a -f "$far/Later/code/shared/MeteoSettings.blood" -a -f "$far/Later/models/Moulin.sculta" -a -f "$far/Later/ui/Magasin.ui" || stop "tomorrow, a file is missing"
  # And what was taken away is no longer given.
  rm -r "$far/kits/meteo"; ! "$far/build/studio" find brouillard >"$far/said" || stop "a deleted kit is still given" "$far/said"
  # A missing tool is said, never hidden.
  rm "$far/build/bloodstudio-audio"; "$far/build/studio" find épée | grep -q '"missing":\["les sons' || stop "missing sounds are not said"
}

# 8. One picture for each choice, the same twice.
pictures() {
  local out="${pages:-$tmp/pages}" n=0 words
  mkdir -p "$out"
  for words in épée boutique "kit monde" "modele foret" "effet feu" musique barre; do
    n=$((n + 1))
    "$studio" find $words --images "$out/$n" >"$tmp/pictures" || stop "pictures of $words" "$tmp/pictures"
    # A kit that draws nothing says so: that is its answer, not a missing picture.
    grep -v "ce kit n'a ni écran ni carte à montrer" "$tmp/pictures" | grep -q '"no_image"' && stop "a choice of $words has no picture" "$tmp/pictures"
    while read -r file; do test -s "$file" || stop "$file is missing"; done < <(sed -n 's/.*"image":"\([^"]*\)".*/\1/p' "$tmp/pictures")
    [[ $(grep -c '<img ' "$out/$n/index.html") -eq $(grep '^{"name"' "$tmp/pictures" | grep -vc '"no_image"') ]] || stop "the page of $words forgets a picture"
  done
  "$studio" find épée --images "$tmp/again" >/dev/null; diff -r "$out/1" "$tmp/again" || stop "two pages are not the same"
  mkdir "$tmp/mine"; echo 'my page' >"$tmp/mine/index.html"
  ! "$studio" find épée --images "$tmp/mine" >/dev/null || stop "a page of someone else was replaced"
  [[ "$(ls "$tmp/mine")" == index.html && "$(cat "$tmp/mine/index.html")" == 'my page' ]] || stop "a page of someone else was changed"
}
# A part says itself that it went to its end.
parts=(mixed kits "models 0" "models 1" "models 2" "models 3" refusals tomorrow pictures)
for part in "${parts[@]}"; do
  (set -euo pipefail; trap - EXIT; $part; echo done >"$tmp/${part// /}.passed") &
  while [[ $(jobs -rp | wc -l) -ge 4 ]]; do wait -n || true; done
done
wait
for part in "${parts[@]}"; do test -f "$tmp/${part// /}.passed" || stop "the part « $part », see above"; done
echo "studio find test passed: $(wc -l <"$tmp/asks") things, each found by its name"
