#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the commands that have their own program.
# Usage: bash tools/build-tools.sh [NAME…]
# Without a name: all. Those that share their code become one file, build/leger/ensemble, that
# answers by the name it is called by: see tools/leger/README.md.
# With names: each one alone, two at a time. Quicker after a change in one of them.
set -euo pipefail
cd "$(dirname "$0")/../studio"
export PATH="$HOME/.blood-studio/bin:$PATH"
mkdir -p ../build/leger
together=(robot judge find balance theme stats film ops mcp paint pixel replay render_cli variant compat texture world lang plugin ways plan git pret fautes rojo perso effets vitrine niveau armes objets kit
  ux anim model styles bloodstudio)
# `vm` has a profile (studio/vm/profile_tests.blood). A compiler that cannot read it builds without: the same answers, 5 % slower.
# `audio` and `vfx` work for seconds on end: alone, they can ask the compiler for more.
# `clip` loses 30 % of its speed with the others, and `desk` 3 to 5 %: a film and a window are waited for.
# `pack` and `proof` copy themselves elsewhere under other names: they stay small, and alone.
# `api` is started by each `studio check` and knows itself by its own bytes: a small file is soon read.
apart=(vm desk clip audio vfx pack proof api)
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
  garde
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
if [ $pkg = outils ]; then cd ../tools/outils && blood build --release outils.main --opt 2 -o ../../build/bloodstudio-outils; elif [ $pkg = vm ]; then if make --pgo use=vm/vm.profdata 2> ../build/leger/vm.dit; then if ! grep -q unprofiled ../build/leger/vm.dit; then cat ../build/leger/vm.dit; else echo "vm : des fonctions récentes ne sont pas dans son profil ; ce n'\''est pas une erreur, il marche pareil"; fi; else cat ../build/leger/vm.dit; echo "vm : construit sans son profil ; il marche pareil, un peu moins vite"; make; fi; else make; fi'
}
if [[ $# -gt 0 ]]; then alone "$@"; exit; fi
(cd ../tools/leger && blood build --release leger.main --opt 2 -o ../../build/leger/leger)
# One line every twenty seconds at most, until the end of `make`: a silent build looks stopped.
../build/leger/leger veille $$ $PPID &
if ../build/leger/leger construire . ../build "${together[@]}"; then alone "${apart[@]}"; else
  echo "build-tools: the programs are built one by one: same commands, twice the weight" >&2
  alone "${together[@]}" "${apart[@]}"
fi
