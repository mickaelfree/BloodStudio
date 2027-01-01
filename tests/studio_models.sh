#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds every model of examples/models twice, compares the files byte for
# byte, and draws them. With --tools, only builds the programs. Nothing here
# can reach Roblox.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
fail() { echo "studio_models: $1" >&2; exit 1; }

# The viewer is not yet a member of studio/workspace.blood: build it in a copy.
build="$root/build/model-test"
[[ ! -L "$build" ]] || fail "$build must not be a link"
rm -rf "${build:?}/src" "${build:?}/out"
mkdir -p "$build/src/vendor" "$build/out/a" "$build/out/b"
for name in rbxl mesh render model vendor/lz4; do cp -r "$root/studio/$name" "$build/src/$name"; done
rm -rf "$build/src/render/cli"
printf 'Workspace {\n    members: ["rbxl", "mesh", "render", "model", "vendor/lz4"]\n    toolchain: "0.0.29"\n}\n' > "$build/src/workspace.blood"
cp "$root/studio/package.lock" "$build/src/package.lock"
(cd "$build/src/model" && blood check >&2 && blood lint 2>&1 | { grep -E "model/|ok:" || true; } >&2) & checked=$!
(cd "$build/src" && blood build --release model_view.main --opt 3 -o ../studio-model >&2) & viewed=$!
(cd "$root/sculta" && blood build --release scultab.main --opt 3 -o "$build/sculta-blood" >&2) & shaped=$!
wait "$checked" || fail "the viewer has a mistake"
wait "$viewed" || fail "the viewer does not build"
wait "$shaped" || fail "sculta does not build"
[[ "${1:-}" != --tools ]] || exit 0

out="$build/out"
one() {
    local name=$1 said
    said="$("$build/sculta-blood" make "$root/examples/models/$name.sculta" -o "$out/a" 2>"$out/$name.txt")" || { echo "$said"; cat "$out/$name.txt"; return 1; } >&2
    "$build/sculta-blood" make "$root/examples/models/$name.sculta" -o "$out/b" >/dev/null 2>&1 || return 1
    echo "$said"
    [[ "$said" != *OPEN* && "$said" != *PROBLEM* ]] || return 1
    "$build/studio-model" "$out/a" "$name" >/dev/null || return 1
    "$build/studio-model" "$out/b" "$name" >/dev/null || return 1
}
jobs=()
for text in "$root"/examples/models/*.sculta; do
    one "$(basename "$text" .sculta)" & jobs+=($!)
    (( ${#jobs[@]} % 2 )) || wait "${jobs[-2]}" "${jobs[-1]}" || fail "a model is wrong"
done
for job in "${jobs[@]}"; do wait "$job" || fail "a model is wrong"; done
diff -r "$out/a" "$out/b" >&2 || fail "the same text gives other files"
# No Roblox number is ever made up.
if grep -Eq '_id":"[^"]' "$out"/a/*.json || grep -rq rbxassetid "$root/examples/models"; then fail "a Roblox number was written"; fi

# What is wrong is said.
printf 'A = box(1,1,1) | bevell(0.1)\n' > "$out/Faux.sculta"
if said="$("$build/sculta-blood" make "$out/Faux.sculta" -o "$out/c" 2>&1)"; then fail "a wrong word passed"; fi
[[ "$said" == *"line 1"*bevell* ]] || fail "the wrong word is not named: $said"

# A drawing of the same outline overlaps, another one is measured.
python3 - "$out" <<'PY'
import struct, sys, zlib
def png(path, w, h, full):
    rows = b"".join(b"\0" + b"".join(b"\x30\x40\x50" if full(x, y) else b"\xf0\xf2\xf4" for x in range(w)) for y in range(h))
    def part(kind, data): return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b""))
png(sys.argv[1] + "/same.png", 260, 200, lambda x, y: 30 <= x < 230 and 20 <= y < 70 or 30 <= x < 80 and 20 <= y < 145)
png(sys.argv[1] + "/other.png", 260, 200, lambda x, y: 30 <= x < 230 and 20 <= y < 70 or 130 <= x < 180 and 20 <= y < 145)
PY
printf 'A = [box(4,1,1), box(1,1,2) | move(-1.5,0,-1)]\n' > "$out/Equerre.sculta"
said="$("$build/sculta-blood" make "$out/Equerre.sculta" -o "$out/c" --against "$out/same.png" 2>/dev/null)"
[[ "$said" == *"overlap with the drawing: 1.0 "* || "$said" == *"drawing: 0.99"* ]] || fail "the same outline does not overlap: $said"
said="$("$build/sculta-blood" make "$out/Equerre.sculta" -o "$out/c" --against "$out/other.png" 2>/dev/null)"
[[ "$said" == *"drawing: 0."[4-7]* && "$said" == *"foot"*"too"* && -s "$out/c/Equerre-against.png" ]] || fail "the other outline is not measured: $said"
echo "studio_models: $(ls "$out"/a/*.glb | wc -l) models, the same twice, drawn"
