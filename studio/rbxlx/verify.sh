#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Prove with Lune, an independent reader, that the binary place holds the same
# tree and the same values as the XML, and that a graft leaves the rest alone.
#   bash studio/rbxlx/verify.sh [build/studio]
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
here="$root/studio/rbxlx"
studio="$(realpath "${1:-$root/build/studio}")"
export PATH="$root/build/tools:$PATH"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# A small program around the package, outside the repository.
cp -r "$root/studio" "$tmp/studio"
mkdir "$tmp/studio/greffe"
sed -i 's/members: \[/members: ["greffe", /' "$tmp/studio/workspace.blood"
cat >"$tmp/studio/greffe/package.blood" <<'BLOOD'
Package {
    name: "greffe"
    entry: "greffe.main"
    caps: [.Env, .Stdio, .Fs]
    deps: [Dep { name: "rbxl" }, Dep { name: "rbxlx" }]
}
BLOOD
cat >"$tmp/studio/greffe/main.blood" <<'BLOOD'
namespace greffe

// greffe IN.rbxlx OUT.rbxl | greffe BASE.rbxl IN.rbxlx OUT.rbxl
pub fn main() fails { std.sys.IoError, std.Malformed, rbxl.Bad } {
    provide { std.sys.Host } {
        let a = std.os.args()
        let text = std.sys.Fs.read_text(a[a.len() - 2])?
        try {
            let place = if a.len() == 2 { rbxlx.parse(text)? } else { rbxl.open(std.sys.Fs.read(a[0])?)? }
            let paths = if a.len() == 2 { Vec.new<str>() } else { rbxlx.graft(mut place, text)? }
            std.sys.Fs.write(a[a.len() - 1], place.save()?)?
            for path in paths { std.sys.Stdio.write_out("$path\n")? }
        } catch {
            rbxl.Bad { reason } => {
                std.sys.Stdio.eprintln(reason)
                fail rbxl.Bad { reason }
            },
            _ => ?,
        }
    }
}
BLOOD
(cd "$tmp/studio" && blood build --release greffe.main --opt 3 -o "$tmp/greffe")

# One small game with every class, property and awkward value of our exporters.
"$studio" new "$tmp/All" >/dev/null
cp "$here/examples/All.ui" "$tmp/All/ui/All.ui"
printf 'seat Chair 9 1 9 2 1 2\nadd Plain 9.125 1.3 -7 0.1 2 3\n' >>"$(ls "$tmp"/All/maps/*.scene | head -1)"
printf 'preset coin\nseed 3\nasset 123456\n' >"$tmp/All/sounds/Asset.sound"

for game in "$tmp/All" "$root"/games/*/; do
  name="$(sed -n 's/^name //p' "$game/studio.game")"
  "$studio" build "$game" >/dev/null
  xml="$game/build/$name.rbxlx"
  "$tmp/greffe" "$xml" "$tmp/one.rbxl"
  "$tmp/greffe" "$xml" "$tmp/two.rbxl"
  cmp "$tmp/one.rbxl" "$tmp/two.rbxl"
  lune run "$here/verify.luau" same "$xml" "$tmp/one.rbxl"
  # A game as Roblox Studio saves it, then as Rojo writes it.
  for style in full sparse; do
    lune run "$here/verify.luau" base "$style" "$tmp/base.rbxl"
    "$tmp/greffe" "$tmp/base.rbxl" "$xml" "$tmp/one.rbxl" >"$tmp/paths"
    "$tmp/greffe" "$tmp/base.rbxl" "$xml" "$tmp/two.rbxl" >/dev/null
    cmp "$tmp/one.rbxl" "$tmp/two.rbxl"
    lune run "$here/verify.luau" graft "$tmp/base.rbxl" "$xml" "$tmp/one.rbxl" "$tmp/paths"
    # The next build replaces what the last one added.
    "$tmp/greffe" "$tmp/one.rbxl" "$xml" "$tmp/two.rbxl" >"$tmp/again"
    cmp "$tmp/paths" "$tmp/again"
    lune run "$here/verify.luau" same "$tmp/one.rbxl" "$tmp/two.rbxl"
  done
done
echo "graft verified"
