#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Every case of studio/cloud against the local fake Roblox, through the real
# curl. Nothing here can reach Roblox: see the curl wrapper below.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
for tool in blood lune curl; do
  command -v "$tool" >/dev/null || { echo "Missing $tool: run bash tools/cloud-setup.sh" >&2; exit 2; }
done

# The test program needs a workspace of its own, outside studio/.
build="$root/build/cloud-test"
mkdir -p "$build"
rm -rf "${build:?}/cloud" "${build:?}/probe" "${build:?}/compte"
cp -r "$root/studio/cloud" "$root/studio/compte" "$root/tests/cloud/probe" "$build/"
rm -rf "$build/cloud/https" "$build/cloud/"*_tests.blood "$build/compte/cli" "$build/compte/"*_tests.blood
sed -i '/test_/d' "$build/cloud/package.blood" "$build/compte/package.blood"
printf 'Workspace {\n    members: ["probe", "cloud", "compte"]\n    toolchain: "0.0.29"\n}\n' > "$build/workspace.blood"
(cd "$build" && blood build --release probe.main --opt 2 -o probe-bin >&2)

work="$(mktemp -d)"
server=
trap '[[ -z "$server" ]] || kill "$server" 2>/dev/null || true; rm -rf "$work"' EXIT
mkdir "$work/bin" "$work/tmp" "$work/secret"

# Record what other programs could see, then run the real program. Any direct
# connection to port 443 goes to this machine.
for name in curl sh sleep; do
  real="$(command -v "$name")"
  extra=; [[ $name != curl ]] || extra="--resolve '*:443:127.0.0.1'"
  printf '#!/bin/bash\nprintf "%%s\\n" "%s" "$@" >> "%s/args.log"\nexec "%s" "$@" %s\n' "$name" "$work" "$real" "$extra" > "$work/bin/$name"
  chmod +x "$work/bin/$name"
done

# Signs that would break a badly quoted option.
key='fake"key\with$signs%5f3a'
head -c 300000 /dev/urandom > "$work/noise"
{ printf '<roblox!\x89\xff\r\n\x1a\n\x00\x00'; cat "$work/noise"; } > "$work/one.rbxl"
{ printf '<roblox!\x89\xff\r\n\x1a\n\x00\x00two'; cat "$work/noise"; } > "$work/two.rbxl"
printf '<roblox version="4"></roblox>' > "$work/three.rbxlx"
cp "$work/one.rbxl" "$work/place.rbxl"

FAKE_ROBLOX_KEY="$key" lune run "$root/tests/cloud/server.luau" "$work/place.rbxl" > "$work/server.log" 2>&1 &
server=$!
for _ in $(seq 100); do [[ ! -s "$work/server.log" ]] || break; sleep 0.05; done
url="$(head -1 "$work/server.log")"
[[ "$url" == http://127.0.0.1:* ]] || { cat "$work/server.log" >&2; exit 1; }

ask() { curl -q -sS --fail --noproxy '*' --max-time 10 "$@"; }
fault() { ask -d "$1" "$url/_test/fault" >/dev/null; }
config() { ask -d "$1" "$url/_test/config" >/dev/null; }
reset() { ask -X POST "$url/_test/reset" >/dev/null; }
seen() { ask "$url/_test/log"; }
count() { seen | { grep -o "\"method\":\"$1\",\"path\":\"$2" || true; } | wc -l; }

# A proxy that answers nothing: the test address must not use it.
run() {
  env -u no_proxy -u NO_PROXY PATH="$work/bin:$PATH" TMPDIR="$work/tmp" HTTP_PROXY=http://127.0.0.1:9 http_proxy=http://127.0.0.1:9 \
    HTTPS_PROXY=http://127.0.0.1:9 https_proxy=http://127.0.0.1:9 \
    ROBLOX_API_KEY="$key" STUDIO_ROBLOX_URL="$url" "$@" 2>&1 || true
}
probe() { run "$build/probe-bin" "$@"; }

passed=0
check() { # NAME EXPECTED ACTUAL: EXPECTED is a pattern
  # shellcheck disable=SC2053
  if [[ "$3" == $2 ]]; then passed=$((passed + 1)); else
    printf 'FAIL %s\n  expected: %s\n  actual:   %s\n' "$1" "$2" "$3" >&2
    seen >&2; echo >&2; cat "$work/server.log" >&2
    exit 1
  fi
  printf '%s\n' "$3" >> "$work/shown.log"
}
same() { cmp "$2" "$3" >&2 && passed=$((passed + 1)) || { echo "FAIL $1: files differ" >&2; exit 1; }; }

P=123456

# Before any request
check "no key" "fail 0 false Aucune clé Roblox.*ROBLOX_API_KEY marche aussi." "$(run env -u ROBLOX_API_KEY "$build/probe-bin" latest $P)"
check "bad key" "fail 0 false La variable ROBLOX_API_KEY*" "$(run env ROBLOX_API_KEY='a b' "$build/probe-bin" latest $P)"
check "bad test address" "fail 0 false STUDIO_ROBLOX_URL*" "$(run env STUDIO_ROBLOX_URL=http://example.com "$build/probe-bin" latest $P)"
check "empty test address" "fail 0 false STUDIO_ROBLOX_URL*" "$(run env STUDIO_ROBLOX_URL= "$build/probe-bin" latest $P)"
check "bad place" "fail 0 false Numéro de place*" "$(probe latest 12/../3)"
check "not a place" "fail 0 false Ce fichier*" "$(probe upload $P "$work/noise" draft)"
check "silence so far" "[[]]" "$(seen | tr '{}' '[]')"

# Reading
check "latest" "ok 1" "$(probe latest $P)"
check "download" "ok *" "$(probe download $P "$work/got")"
same "downloaded bytes" "$work/one.rbxl" "$work/got"
check "the key stays off the file server" '*"key":false,"method":"GET","path":"/cdn/*' "$(seen)"
check "the key is sent to the API" '*"key":true,"method":"GET","path":"/asset-delivery-api/*' "$(seen)"
reset

# Writing
check "draft" "ok 2" "$(probe upload $P "$work/two.rbxl" draft)"
same "uploaded bytes" "$work/two.rbxl" "$work/place.rbxl"
check "saved as a draft" '*"number":2,"published":false*' "$(ask "$url/_test/state")"
check "live" "ok 3" "$(probe upload $P "$work/three.rbxlx" live)"
same "uploaded text" "$work/three.rbxlx" "$work/place.rbxl"
check "published" '*"number":3,"published":true*' "$(ask "$url/_test/state")"
check "one request each" 2 "$(count PATCH /assets)"
check "latest after uploads" "ok 3" "$(probe latest $P)"
check "one version" "ok *" "$(probe download_version $P "$work/got" 2)"
same "bytes of that version" "$work/two.rbxl" "$work/got"
{ cat "$work/one.rbxl"; head -c 30000000 /dev/zero; } > "$work/big.rbxl"
check "30 MB" "ok 4" "$(probe upload $P "$work/big.rbxl" draft)"
check "30 MB back" "ok *" "$(probe download $P "$work/got")"
same "30 MB intact" "$work/big.rbxl" "$work/got"
config '{"polls":3}'
check "slow operation" "ok 5" "$(probe upload $P "$work/one.rbxl" draft)"
config '{"polls":1000000}'
reset; config '{"polls":1000000}'
check "endless operation" "fail 200 true Résultat non confirmé*" "$(run env PROBE_FAST=1 "$build/probe-bin" upload $P "$work/one.rbxl" draft)"
check "endless: sent once" 1 "$(count PATCH /assets)"
reset; config '{"operationError":"Bad\nplace"}'
check "failed operation" "fail 200 false Roblox a refusé cette version. Roblox : Bad place" "$(probe upload $P "$work/one.rbxl" draft)"
reset

# Refusals
check "401" "fail 401 false Clé refusée*" "$(run env ROBLOX_API_KEY=other "$build/probe-bin" latest $P)"
check "401 upload" "fail 401 false Clé refusée*" "$(run env ROBLOX_API_KEY=other "$build/probe-bin" upload $P "$work/big.rbxl" draft)"
check "403" "fail 403 false *asset:read*" "$(probe latest 403403)"
check "403 download" "fail 403 false *legacy-asset:manage*" "$(probe download 403403 "$work/x")"
check "403 upload" "fail 403 false *universe:publish*" "$(probe upload 403403 "$work/one.rbxl" live)"
check "404" "fail 404 false Introuvable*" "$(probe latest 42)"
check "404 download" "fail 404 false Introuvable*" "$(probe download 42 "$work/x")"
check "404 upload" "fail 404 false Introuvable*" "$(probe upload 42 "$work/one.rbxl" draft)"

# Slow down: only reads wait
reset
fault '{"path":"/assets","status":429,"headers":{"retry-after":"1"}}'
begin=$(date +%s%N)
check "429 read" "ok 6" "$(probe latest $P)"
check "429 read waited" 1 "$(( ($(date +%s%N) - begin) / 1000000 >= 1000 ))"
check "429 read asked twice" 2 "$(count GET /assets)"
fault '{"path":"/cdn","status":429,"headers":{"retry-after":"1"}}'
check "429 file" "ok *" "$(probe download $P "$work/got")"
fault '{"path":"/assets","status":429,"headers":{"retry-after":"3600"}}'
check "429 too long" "fail 429 false *3600 s." "$(probe latest $P)"
reset; fault '{"method":"PATCH","status":429,"headers":{"retry-after":"1"}}'
check "429 upload" "fail 429 false Limite*" "$(probe upload $P "$work/one.rbxl" draft)"
check "429 upload sent once" 1 "$(count PATCH /assets)"
reset; fault '{"path":"/assets/v1/operations","status":429,"headers":{"retry-after":"1"}}'
check "429 while following" "ok 7" "$(probe upload $P "$work/one.rbxl" draft)"
check "429 while following: sent once" 1 "$(count PATCH /assets)"

# Trouble on the way
reset; fault '{"path":"/assets","status":500}'
check "500 read" "fail 500 false Roblox est en panne*" "$(probe latest $P)"
reset; fault '{"method":"PATCH","status":500,"apply":true}'
check "500 upload" "fail 500 true Résultat non confirmé*" "$(probe upload $P "$work/one.rbxl" live)"
check "500 upload sent once" 1 "$(count PATCH /assets)"
check "500 upload had happened" "ok 8" "$(probe latest $P)"
reset; fault '{"method":"PATCH","cut":true}'
check "cut upload" "fail 200 true Résultat non confirmé*" "$(probe upload $P "$work/one.rbxl" live)"
check "cut upload sent once" 1 "$(count PATCH /assets)"
reset; fault '{"path":"/assets/v1/operations","status":500,"times":2}'
check "short outage while following" "ok 10" "$(probe upload $P "$work/one.rbxl" draft)"
reset; fault '{"path":"/assets/v1/operations","status":500,"times":100}'
check "long outage while following" "fail 500 true Résultat non confirmé*" "$(run env PROBE_FAST=1 "$build/probe-bin" upload $P "$work/one.rbxl" draft)"
reset; fault '{"path":"/assets/v1/operations","status":200,"body":"{\"path\":\"operations/op-other\",\"done\":true}"}'
check "someone else's operation" "fail 200 true *" "$(probe upload $P "$work/one.rbxl" draft)"
reset; fault '{"path":"/cdn","cut":true}'
check "cut file" "fail 200 false La réponse de Roblox a été coupée." "$(probe download $P "$work/x")"
reset; fault '{"path":"/cdn","status":200,"body":"<html>"}'
check "not a place" "fail 200 false Le fichier reçu n'est pas*" "$(probe download $P "$work/x")"
reset; fault '{"path":"/assets","status":200,"body":"<html>"}'
check "not JSON" "fail 200 false Réponse de Roblox incompréhensible." "$(probe latest $P)"
check "nobody listens" "fail 0 false Roblox est injoignable*" "$(run env STUDIO_ROBLOX_URL=http://127.0.0.1:1 "$build/probe-bin" upload $P "$work/one.rbxl" live)"

# Redirections and strange addresses are never followed
reset; fault "{\"path\":\"/assets\",\"status\":302,\"headers\":{\"location\":\"$url/stolen\"}}"
check "redirected API" "fail 302 false *pas été suivie*" "$(probe latest $P)"
fault "{\"path\":\"/cdn\",\"status\":302,\"headers\":{\"location\":\"$url/stolen\"}}"
check "redirected file" "fail 302 false *" "$(probe download $P "$work/x")"
fault "{\"method\":\"PATCH\",\"status\":307,\"headers\":{\"location\":\"$url/stolen\"}}"
check "redirected upload" "fail 307 true *" "$(probe upload $P "$work/one.rbxl" live)"
check "nothing followed" 0 "$(count '[A-Z]*' /stolen)"
fault '{"path":"/asset-delivery-api","status":200,"body":"{\"location\":\"https://evil.example/a.rbxcdn.com/\"}"}'
check "foreign file server" "fail 200 false *inattendue*" "$(probe download $P "$work/x")"

# Pages: newest first is enough, the other order is read to the end
reset
fault '{"path":"/assets","status":200,"body":"{\"assetVersions\":[{\"path\":\"assets/123456/versions/1\"},{\"path\":\"assets/123456/versions/2\"}],\"nextPageToken\":\"a b\"}"}'
fault '{"path":"/assets","status":200,"body":"{\"assetVersions\":[{\"path\":\"assets/123456/versions/99\"}]}"}'
check "oldest first" "ok 99" "$(probe latest $P)"

# Rollback and creation
reset
check "rollback" "ok 13" "$(probe rollback $P 2)"
same "old bytes are back" "$work/two.rbxl" "$work/place.rbxl"
check "rollback to nothing" "fail 404 false *" "$(probe rollback $P 999)"
fault '{"method":"POST","path":"/assets","cut":true}'
check "cut rollback" "fail 200 true *" "$(probe rollback $P 1)"
check "create" "ok 900001 900002" "$(probe create 'Été "\ $x')"
check "created name" '*"name":"Été \\"\\\\ $x"*' "$(ask "$url/_test/state")"
fault '{"path":"/cloud/v2","status":403}'
check "created without its name" "fail 403 true Le jeu est créé (univers 900003, place 900004)*universe.place:write*" "$(probe create Two)"
check "bad name" "fail 0 false Le nom*" "$(probe create ' ')"

# The real address goes through HTTPS_PROXY. This proxy refuses everything.
reset
check "proxy" "fail 0 false *" "$(run env -u STUDIO_ROBLOX_URL HTTPS_PROXY="$url" https_proxy="$url" "$build/probe-bin" latest $P)"
check "proxy asked, without the key" '[[]{*"host":"apis.roblox.com:443","key":false,"method":"CONNECT"*}[]]' "$(seen)"

# The key was never shown, passed as an argument or written anywhere. The log
# of the arguments proves that both programs were watched.
grep -q '^curl$' "$work/args.log" && grep -q '^sh$' "$work/args.log"
if grep -rlF -e "$key" -e 5f3a "$work" "$build/probe-bin"; then echo "FAIL: the key was written above" >&2; exit 1; fi
if grep -F -e fake "$work/args.log"; then echo "FAIL: the key is in the arguments" >&2; exit 1; fi
[[ -z "$(ls -A "$work/tmp")" ]] || { echo "FAIL: temporary files were left" >&2; exit 1; }
echo "cloud: $((passed + 3)) checks passed against the local fake Roblox"
