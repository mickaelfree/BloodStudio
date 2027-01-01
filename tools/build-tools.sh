#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the commands that have their own program.
# Usage: bash tools/build-tools.sh [NAME…]
# Without a name: all. Those that share their code become one file, build/leger/ensemble, that
# answers by the name it is called by: see tools/leger/README.md.
# With names: each one alone, two at a time. Quicker after a change in one of them.
# --combien: how many steps, for the Makefile, which begins the count. Each step says its rank and the time.
set -euo pipefail
cd "$(dirname "$0")/../studio"
export PATH="$HOME/.blood-studio/bin:$PATH"
mkdir -p ../build/leger
together=(robot judge find balance theme stats film ops mcp paint pixel replay render_cli variant compat texture world lang plugin ways plan api git pret fautes rojo perso effets vitrine niveau armes objets kit
  ux anim model styles bloodstudio)
# `vm` has a profile (studio/vm/profile_tests.blood). A compiler that cannot read it builds without: the same answers, 5 % slower.
# `audio` and `vfx` work for seconds on end: alone, they can ask the compiler for more.
# `clip` loses 30 % of its speed with the others, and `desk` 3 to 5 %: a film and a window are waited for.
# `pack` and `proof` copy themselves elsewhere under other names: they stay small, and alone.
apart=(vm desk clip audio vfx pack proof)
# A new tool: one word on a line of its own, here. One whose rights the one file cannot take goes in `apart`.
together+=(
  arret
  chemins
  code
  comportement
  contenus
  demande
  dialogue
  ecrans
  essai
  graphe
  lien
  lignes
  maillage
  media
  messages
  poids
  prefab
  regles
  retouches
  retour
  rig
  sauve
  tables
  terrain
  tuiles
  veille
)
# They read the Roblox key: each keeps a file of its own, as bloodstudio-https does.
apart+=(compte enligne envoi)
# The tools of the repository itself: a package apart, that `studio pack` does not take.
if [[ -d ../tools/outils ]]; then apart+=(outils); fi
# A package that other commands also use has its program in a folder `cli`, named NAME_cli.
alone() {
  printf '%s\n' "$@" | xargs -P2 -I{} sh -c 'pkg={}; out=bloodstudio-{}; opt=2
if [ -d {}/cli ]; then pkg={}_cli; fi
case {} in code) pkg=lsp_cli ;; model) pkg=model_view ;; audio) pkg=studio_audio; opt=3 ;; ux|vfx) opt=3 ;; bloodstudio) out=bloodstudio; opt=3 ;; styles) exec bash styles/build.sh ;; esac
make() { blood build --release $pkg.main --opt $opt "$@" -o ../build/$out; }
# The step says it already: what `blood` adds when all goes well is not said twice.
if [ -n "$STUDIO_ETAPES" ]; then ../build/leger/leger etape ../build "$out"; exec >/dev/null; fi
if [ $pkg = outils ]; then cd ../tools/outils && blood build --release outils.main --opt 2 -o ../../build/bloodstudio-outils; elif [ $pkg = vm ]; then 
  # Functions changed since the profile: three lines that look like a fault, said in one.
  said=$(make --pgo use=vm/vm.profdata 2>&1) || { printf "%s\n" "$said" >&2; echo "bloodstudio-vm: built without its profile" >&2; said=; make; }
  printf "%s\n" "$said" | sed "/^warning: pgo:/,/^  re-collect/d;/^ok:/d;/^\$/d" >&2
  old=$(printf "%s\n" "$said" | sed -n "s/^warning: pgo: \([0-9]*\) stale fn.*/\1/p" | head -1)
  if [ -n "$old" ]; then echo "  bloodstudio-vm : $old fonctions ont changé depuis son profil de vitesse. Ce n est pas une erreur." >&2; fi
  if [ -z "$STUDIO_ETAPES" ]; then printf "%s\n" "$said" | grep "^ok:" || true; fi
else make; fi'
}
if [[ "${1:-}" == --combien ]]; then echo $((${#apart[@]} + 1)); exit; fi
if [[ $# -gt 0 ]]; then alone "$@"; exit; fi
(cd ../tools/leger && blood build --release leger.main --opt 2 -o ../../build/leger/leger >/dev/null)
export STUDIO_ETAPES=1
# `studio` plays a game with this one: it comes first.
alone vm
rest=()
for name in "${apart[@]}"; do if [[ $name != vm ]]; then rest+=("$name"); fi; done
../build/leger/leger etape ../build "${#together[@]} programmes en un seul, le plus long : deux à trois minutes"
# The compiler says nothing for minutes: show that it works.
(while sleep 30 >/dev/null 2>&1; do echo "           … toujours en cours, $SECONDS s"; done) &
beat=$!
trap 'kill "$beat" 2>/dev/null || true' EXIT
if ../build/leger/leger construire . ../build "${together[@]}"; then kill "$beat" 2>/dev/null || true; alone "${rest[@]}"; else
  kill "$beat" 2>/dev/null || true
  echo "build-tools: the programs are built one by one: same commands, twice the weight" >&2
  alone "${together[@]}" "${rest[@]}"
fi
