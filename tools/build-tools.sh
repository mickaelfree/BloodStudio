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
mkdir -p ../build
all=$#
[[ $# -gt 0 ]] || set -- robot judge find balance theme stats film proof ops mcp vm clip paint pixel replay render_cli desk variant compat texture world lang plugin pack ways plan api git pret fautes rojo perso effets vitrine niveau armes objets kit regles media prefab ecrans code envoi veille sauve lignes rig comportement dialogue tuiles graphe poids
# The tools of the repository itself: a package apart, that `studio pack` does not take.
if [[ $all -eq 0 && -d ../tools/outils ]]; then set -- "$@" outils; fi
# `theme`, `lang`, `api`, `film`, `armes`, `prefab` and `lsp` are also parts of other commands: their programs are packages of their own.
# `vm` has a profile (studio/vm/profile_tests.blood). A compiler that cannot read it builds without: the same answers, 5 % slower.
printf '%s\n' "$@" | xargs -P2 -I{} sh -c 'pkg={}; case $pkg in theme|lang|api|film|armes|prefab|lignes|maillage|tuiles) pkg=${pkg}_cli ;; code) pkg=lsp_cli ;; esac
make() { blood build --release $pkg.main --opt 2 "$@" -o ../build/bloodstudio-{}; }
if [ $pkg = outils ]; then cd ../tools/outils && blood build --release outils.main --opt 2 -o ../../build/bloodstudio-outils; elif [ $pkg = vm ]; then make --pgo use=vm/vm.profdata || { echo "bloodstudio-vm: built without its profile" >&2; make; }; else make; fi'
}
if [[ $# -gt 0 ]]; then alone "$@"; exit; fi
(cd ../tools/leger && blood build --release leger.main --opt 2 -o ../../build/leger/leger)
if ../build/leger/leger construire . ../build "${together[@]}"; then alone "${apart[@]}"; else
  echo "build-tools: the programs are built one by one: same commands, twice the weight" >&2
  alone "${together[@]}" "${apart[@]}"
fi
