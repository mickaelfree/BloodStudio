#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Shapes and pictures of a game. With --probe, only build the program that
# tries files. Nothing here can reach Roblox.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"

# The probe needs a workspace of its own, outside studio/.
build="$root/build/mesh-test"
mkdir -p "$build"
rm -rf "${build:?}/mesh" "${build:?}/probe"
cp -r "$root/studio/mesh" "$build/mesh"
mv "$build/mesh/probe" "$build/probe"
printf 'Workspace {\n    members: ["probe", "mesh"]\n    toolchain: "0.0.29"\n}\n' > "$build/workspace.blood"
cp "$root/studio/package.lock" "$build/package.lock"
(cd "$build" && blood build --release probe.main --opt 3 -o probe-bin >&2)
[[ "${1:-}" != --probe ]] || exit 0

for tool in lune curl; do
  command -v "$tool" >/dev/null || { echo "Missing $tool: run bash tools/cloud-setup.sh" >&2; exit 2; }
done
studio="$build/studio"
(cd "$root/studio" && blood build --release forge.main --opt 2 -o "$studio" >&2) &
building=$!
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
"$build/probe-bin" --make "$work"
# The same numbers as Rustudio on the same files: studio/mesh/README.md.
"$build/probe-bin" --exact "$work"/*.mesh | sed -E '/^v1\./s/ values=.*//' > "$work/read.txt"
LC_ALL=C sort "$work/read.txt" | diff <(LC_ALL=C sort "$root/studio/mesh/expected.txt") -
echo "ok: $(wc -l < "$work/read.txt") shapes give the numbers of Rustudio"
"$build/probe-bin" --speed

# `studio assets`, against the local fake Roblox and through the real curl.
wait "$building"
server=
trap '[[ -z "$server" ]] || kill "$server" 2>/dev/null || true; rm -rf "$work"' EXIT
net="$work/net"; files="$net/online.rbxl.versions"; key='fake"key\with$signs%5f3a'
mkdir -p "$net/bin" "$net/home" "$files"

# Record the arguments of curl and keep every direct connection on this machine.
printf '#!/bin/bash\nprintf "%%s\\n" curl "$@" >> "%s/args.log"\nexec "%s" "$@" --resolve "*:443:127.0.0.1"\n' "$net" "$(command -v curl)" > "$net/bin/curl"
chmod +x "$net/bin/curl"

# Shape 11, pictures 21 to 29, and three files that Roblox does not give.
cp "$work/v4.01.mesh" "$files/11-1.rbxl"
echo iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8BQDwAEhQGAhKmMIQAAAABJRU5ErkJggg== | base64 -d > "$net/dot.png"
places='"11":{"universe":"1","name":"a","versions":[{"number":1,"published":true}]}'
for id in 21 22 23 24 25 26 27 28 29 31 32; do
  cp "$net/dot.png" "$files/$id-1.rbxl"
  places+=",\"$id\":{\"universe\":\"1\",\"name\":\"a\",\"versions\":[{\"number\":1,\"published\":true}]}"
done
printf '{"places":{%s},"nextId":900001}' "$places" > "$files/state.json"

{
  printf '<roblox version="4"><Item class="Workspace" referent="w"><Properties><string name="Name">Workspace</string></Properties>'
  printf '<Item class="MeshPart" referent="m"><Properties><string name="Name">Rock</string><Content name="MeshId"><url>rbxassetid://11</url></Content><Content name="TextureID"><url>http://www.roblox.com/asset/?id=21</url></Content></Properties></Item>'
  printf '<Item class="Sound" referent="s"><Properties><string name="Name">Music</string><Content name="SoundId"><url>rbxassetid://99</url></Content></Properties></Item>'
  for id in 22 23 24 25 26 27 28 29 403403 404404 11; do
    printf '<Item class="Decal" referent="d%s"><Properties><string name="Name">D%s</string><Content name="Texture"><url>rbxassetid://%s</url></Content></Properties></Item>' $id $id $id
  done
  printf '</Item></roblox>'
} > "$net/game.rbxlx"
cat > "$net/pack.luau" <<'END'
local fs, roblox = require("@lune/fs"), require("@lune/roblox")
local folder = require("@lune/process").args[1]
fs.writeFile(folder .. "/game.rbxl", roblox.serializePlace(roblox.deserializePlace(fs.readFile(folder .. "/game.rbxlx"))))
END
lune run "$net/pack.luau" "$net"
# A game with two unions: their forms are small Roblox files, the second one is empty.
cat > "$net/unions.luau" <<'END'
local fs, roblox = require("@lune/fs"), require("@lune/roblox")
local args = require("@lune/process").args
local game = roblox.Instance.new("DataModel")
local world = game:GetService("Workspace")
for id, form in { ["31"] = string.rep("x", 40), ["32"] = "" } do
	local union = roblox.Instance.new("UnionOperation")
	union.Name, union.AssetId, union.Parent = "U" .. id, "https://www.roblox.com//asset/?id=" .. id, world
	local file = roblox.Instance.new("PartOperationAsset")
	file.MeshData = form
	fs.writeFile(args[2] .. "/" .. id .. "-1.rbxl", roblox.serializeModel({ file }))
end
fs.writeFile(args[1] .. "/unions.rbxl", roblox.serializePlace(game))
END
lune run "$net/unions.luau" "$net" "$files"

printf '<roblox!' > "$net/online.rbxl"
FAKE_ROBLOX_KEY="$key" lune run "$root/tests/cloud/server.luau" "$net/online.rbxl" > "$net/server.log" 2>&1 &
server=$!
for _ in $(seq 100); do [[ ! -s "$net/server.log" ]] || break; sleep 0.05; done
url="$(head -1 "$net/server.log")"
[[ "$url" == http://127.0.0.1:* ]] || { cat "$net/server.log" >&2; exit 1; }
ask() { curl -q -sS --fail --noproxy '*' --max-time 10 "$@"; }
fault() { ask -d "$1" "$url/_test/fault" > /dev/null; }
reset() { ask -X POST "$url/_test/reset" > /dev/null; }
seen() { ask "$url/_test/log"; }

run() { # EXIT STATUS, then the command
  local expected="$1" code=0; shift
  env -u no_proxy -u NO_PROXY -u BLOODSTUDIO_ASSETS PATH="$net/bin:$PATH" HOME="$net/home" HTTPS_PROXY=http://127.0.0.1:9 https_proxy=http://127.0.0.1:9 \
    HTTP_PROXY=http://127.0.0.1:9 http_proxy=http://127.0.0.1:9 ROBLOX_API_KEY="$key" STUDIO_ROBLOX_URL="$url" "$@" > "$net/out" 2>&1 || code=$?
  cat "$net/out" >> "$net/shown.log"
  [[ $code == "$expected" ]] || { echo "FAIL: exit $code, expected $expected: $*" >&2; cat "$net/out" >&2; exit 1; }
}
passed=0
has() { # The last answer holds this text
  grep -qF -- "$1" "$net/out" || { echo "FAIL: expected $1" >&2; cat "$net/out" >&2; exit 1; }
  passed=$((passed + 1))
}
same() { [[ "$2" == "$3" ]] || { echo "FAIL $1: expected $2, got $3" >&2; exit 1; }; passed=$((passed + 1)); }
cache="$net/home/.cache/blood-studio/assets"
asked() { seen | { grep -o "\"path\":\"$1" || true; } | wc -l; }

run 0 "$studio" import "$net/game.rbxl" "$net/game"
before="$(cd "$net/game" && find . -type f -exec sha256sum {} + | LC_ALL=C sort)"

# Without a key or a network, the game still builds and nothing is written.
run 1 env -u ROBLOX_API_KEY "$studio" assets "$net/game"
has '"shapes":1,"pictures":11,"present":0,"downloaded":0,"missing":12'
has 'Aucune clé Roblox'
run 1 env STUDIO_ROBLOX_URL=http://127.0.0.1:1 "$studio" assets "$net/game"
has 'Roblox est injoignable'
same "no request yet" "[]" "$(seen | tr '{}' '[]' | sed 's/^\[\[\]\]$/[]/')"
run 0 env -u ROBLOX_API_KEY "$studio" check "$net/game"
run 1 env ROBLOX_API_KEY=other "$studio" assets "$net/game"
has 'Clé refusée par Roblox'
same "a bad key stops the work" 8 "$(asked /asset-delivery-api)"

# These files never enter a project, even through a link.
ln -s "$net/game" "$net/link"
for inside in "$net/game/files" "$net/game" "$net/x/../game/files"; do
  run 2 env BLOODSTUDIO_ASSETS="$inside" "$studio" assets "$net/link"
  has 'hors du projet'
done

# Trouble that passes, a cut, a strange address and two refusals.
reset
fault '{"path":"/asset-delivery-api/v1/assetId/11","status":503}'
fault '{"path":"/asset-delivery-api/v1/assetId/21","status":429,"headers":{"retry-after":"1"}}'
fault '{"path":"/cdn/22","status":503,"times":2}'
fault '{"path":"/cdn/23","cut":true}'
fault '{"path":"/asset-delivery-api/v1/assetId/24","status":200,"body":"{\"location\":\"https://evil.example/a.rbxcdn.com/\"}"}'
fault '{"path":"/asset-delivery-api/v1/assetId/25","status":200,"body":"{\"errors\":[{\"code\":403,\"message\":\"Asset is not approved for the requester\"}]}"}'
fault "{\"path\":\"/cdn/26\",\"status\":302,\"headers\":{\"location\":\"$url/stolen\"}}"
run 1 "$studio" assets "$net/game"
has '"shapes":1,"pictures":11,"present":0,"downloaded":6,"missing":3'
has '{"id":"25","reason":"Roblox refuse ce fichier à cette clé (permission legacy-asset:manage). Roblox : Asset is not approved for the requester"}'
has '{"id":"403403","reason":"Roblox refuse ce fichier'
has '{"id":"404404","reason":"Introuvable sur Roblox.'
has '{"id":"23","reason":"La réponse de Roblox a été coupée."}'
has '{"id":"24","reason":"Roblox a donné une adresse de téléchargement inattendue.'
has '"unreadable":[]'
same "no redirection followed" 0 "$(asked /stolen)"
same "files kept" "11 21 22 27 28 29" "$(ls "$cache" | sort -n | xargs)"
cmp "$cache/11" "$work/v4.01.mesh"
cmp "$cache/21" "$net/dot.png"
same "sounds stay online" 0 "$(asked /asset-delivery-api/v1/assetId/99)"

# The key goes to the API only.
seen > "$net/log.json"
same "key on the file server" 0 "$({ grep -oE '"key":true,"method":"[A-Z]+","path":"/cdn' "$net/log.json" || true; } | wc -l)"
same "requests without the key on the API" 0 "$({ grep -oE '"key":false,"method":"[A-Z]+","path":"/asset-delivery' "$net/log.json" || true; } | wc -l)"

# A second run asks only for what is missing. Damaged files are named.
reset
printf 'version 9.99\nnothing' > "$files/23-1.rbxl"
run 0 "$studio" assets "$net/game"
has '"present":6,"downloaded":4,"missing":0'
has '"unreadable":[{"id":"23","reason":'
same "files asked again" 6 "$(asked /asset-delivery-api)"
reset
run 0 "$studio" assets "$net/game"
has '"present":10,"downloaded":0,"missing":0'
same "only the refused ones" 2 "$(asked /asset-delivery-api)"

# Another folder, and a real address that only meets the proxy of this test.
run 1 env -u STUDIO_ROBLOX_URL HTTPS_PROXY="$url" https_proxy="$url" BLOODSTUDIO_ASSETS="$net/other" "$studio" assets "$net/game"
seen > "$net/proxy.json"
same "hosts reached" '"host":"apis.roblox.com:443","key":false' "$(grep -o '"host":"[^"]*","key":[a-z]*' "$net/proxy.json" | grep -v '"127.0.0.1' | sort -u)"
run 0 env BLOODSTUDIO_ASSETS="$net/other" "$studio" assets "$net/game"
same "chosen folder" 10 "$(ls "$net/other" | wc -l)"

# Unions.
run 0 "$studio" import "$net/unions.rbxl" "$net/unions"
run 0 env BLOODSTUDIO_ASSETS="$net/forms" "$studio" assets "$net/unions"
has '"shapes":2,"pictures":0,"present":0,"downloaded":2,"missing":0'
has '"unreadable":[{"id":"32","reason":"Cette union ne contient aucune forme."}]'

same "the game is unchanged" "$before" "$(cd "$net/game" && find . -type f -exec sha256sum {} + | LC_ALL=C sort)"
grep -q '^curl$' "$net/args.log"
if grep -rlF -e "$key" -e 5f3a "$net"; then echo "FAIL: the key was written above" >&2; exit 1; fi
echo "ok: studio assets, $passed checks against the local fake Roblox"
