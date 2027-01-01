#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the commands that have their own program, two at a time.
# Usage: bash tools/build-tools.sh [NAME…]
set -euo pipefail
cd "$(dirname "$0")/../studio"
export PATH="$HOME/.blood-studio/bin:$PATH"
mkdir -p ../build
[[ $# -gt 0 ]] || set -- robot judge find balance theme stats film proof ops mcp vm clip paint pixel replay render_cli desk variant compat texture world lang plugin pack ways plan api git pret fautes rojo perso effets vitrine niveau armes objets prefab tuiles
# `theme`, `lang`, `api`, `film`, `armes`, `prefab` and `tuiles` are also parts of other commands: their programs are packages of their own.
# `vm` has a profile (studio/vm/profile_tests.blood). A compiler that cannot read it builds without: the same answers, 5 % slower.
printf '%s\n' "$@" | xargs -P2 -I{} sh -c 'pkg={}; case $pkg in theme|lang|api|film|armes|prefab|tuiles) pkg=${pkg}_cli ;; esac
make() { blood build --release $pkg.main --opt 2 "$@" -o ../build/bloodstudio-{}; }
if [ $pkg = vm ]; then make --pgo use=vm/vm.profdata || { echo "bloodstudio-vm: built without its profile" >&2; make; }; else make; fi'
