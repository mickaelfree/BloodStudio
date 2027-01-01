#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# `studio stats` against a fake Roblox on this machine, through the real curl.
# Nothing here can reach Roblox: see the curl wrapper. Two groups run together.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH"
for tool in blood lune curl node; do
  command -v "$tool" >/dev/null || { echo "Missing $tool: run bash tools/cloud-setup.sh" >&2; exit 2; }
done

if [[ -z "${STATS_GROUP:-}" ]]; then
  bash "$root/tools/build-tools.sh" stats >/dev/null
  [[ -x "$root/build/studio" ]] || { echo "Missing build/studio: run make game-tools" >&2; exit 2; }
  STATS_GROUP=figures bash "$0" & first=$!
  STATS_GROUP=troubles bash "$0" & second=$!
  code=0; wait $first || code=1; wait $second || code=1
  [[ $code -eq 0 ]] && echo "studio stats: ok (fake Roblox only, the real one was not tried)"
  exit $code
fi

work="$(mktemp -d)"
server=
trap '[[ -z "$server" ]] || kill "$server" 2>/dev/null || true; rm -rf "$work"' EXIT
mkdir "$work/bin" "$work/tmp"
# Write down the arguments anyone could see. A connection to port 443 stays here.
printf '#!/bin/bash\nprintf "%%s\\n" "$@" >> "%s/args.log"\nexec "%s" "$@" --resolve "*:443:127.0.0.1"\n' "$work" "$(command -v curl)" > "$work/bin/curl"
chmod +x "$work/bin/curl"

key='fake"key\with$signs%5f3a'
FAKE_ROBLOX_KEY="$key" lune run "$root/studio/stats/fake_roblox.luau" > "$work/server.log" 2>&1 &
server=$!
for _ in $(seq 100); do [[ ! -s "$work/server.log" ]] || break; sleep 0.05; done
url="$(head -1 "$work/server.log")"
[[ "$url" == http://127.0.0.1:* ]] || { cat "$work/server.log" >&2; exit 1; }

control() { curl -q -sS --fail --noproxy '*' --max-time 10 "$@"; }
fault() { control -d "$1" "$url/_test/fault" >/dev/null; }
config() { control -d "$1" "$url/_test/config" >/dev/null; }
reset() { control -X POST "$url/_test/reset" >/dev/null; }
asked() { control "$url/_test/log" | { grep -o "$1" || true; } | wc -l; }

# run CODE ARGUMENTS…: the proxies lead nowhere, the test address must not use them.
run() {
  local want=$1 code=0; shift
  env -u no_proxy -u NO_PROXY PATH="$work/bin:$PATH" TMPDIR="$work/tmp" HTTP_PROXY=http://127.0.0.1:9 http_proxy=http://127.0.0.1:9 \
    HTTPS_PROXY=http://127.0.0.1:9 https_proxy=http://127.0.0.1:9 \
    ROBLOX_API_KEY="${KEY-$key}" STUDIO_ROBLOX_URL="${URL-$url}" STUDIO_STATS_WAIT="${WAIT-60}" \
    "${PROGRAM:-$root/build/studio}" stats "$@" > "$work/out" 2>&1 || code=$?
  cat "$work/out" >> "$work/shown.log"
  [[ $code -eq $want ]] || { echo "expected status $want, got $code: stats $*" >&2; cat "$work/out" >&2; exit 1; }
}
has() { grep -qF -- "$1" "${2:-$work/out}" || { echo "missing: $1" >&2; cat "${2:-$work/out}" >&2; exit 1; }; }
hasnt() { ! grep -qF -- "$1" "${2:-$work/out}" || { echo "unexpected: $1" >&2; cat "${2:-$work/out}" >&2; exit 1; }; }
equal() { [[ "$2" == "$3" ]] || { echo "$1: expected $2, got $3" >&2; exit 1; }; }
# A condition on the answer `o`, or on the JSON file given.
js() { node -e 'const o=JSON.parse(require("fs").readFileSync(process.argv[1])),f=id=>o.roblox.figures.find(x=>x.id===id);if(!eval(process.argv[2])){console.error("false: "+process.argv[2]+"\n"+JSON.stringify(o));process.exit(1)}' "${2:-$work/out}" "$1"; }

game="$work/Mine"
mkdir -p "$game/build"
printf 'name Mine\nplace 123456\n' > "$game/studio.game"
printf '{"place_bytes":12345678901234567890,"plays":1}\n' > "$game/build/metrics.json"
printf '<!doctype html>\n<h1>Mine</h1>\n<dl></dl>\n<h2>Parties simulées</h2>\n<p>fin</p>\n</html>\n' > "$game/build/Mine.html"
cp -r "$game/build" "$work/before"
kept() { cmp -s "$work/before/metrics.json" "$game/build/metrics.json" && cmp -s "$work/before/Mine.html" "$game/build/Mine.html" && [[ ! -e "$game/build/stats.json" ]] || { echo "$1: the files of the game changed" >&2; exit 1; }; }
fresh() { rm -rf "$game/build"; cp -r "$work/before" "$game/build"; reset; }

if [[ $STATS_GROUP == figures ]]; then
  run 0 "$game"
  js 'o.ok && o.roblox.universe==="777" && o.roblox.missing.length===0 && o.roblox.figures.length===11'
  js 'o.roblox.now.map(x=>x.value).join()==="1234567,12,89,90,10"'
  js 'f("DailyActiveUsers").value===1500 && f("DailyActiveUsers").before===1000 && f("DailyActiveUsers").change_percent===50 && f("DailyActiveUsers").days===7'
  js 'f("DailyRevenue").value===2100 && f("DailyRevenue").before===1400 && f("AverageRevenuePerUser").value===0.2'
  js 'f("ForwardD1Retention").look && f("ClientMemoryUsageP90").look && !f("DailyActiveUsers").look'
  # The last players are still too recent to have come back.
  js 'Date.parse(f("DailyActiveUsers").to)-Date.parse(f("ForwardD30Retention").to)===30*864e5'
  js 'o.place_bytes>1e19 && o.plays===1 && o.roblox.now.length===5' "$game/build/metrics.json"
  has '"place_bytes":12345678901234567890' "$game/build/metrics.json"
  has 'Sur Roblox' "$game/build/Mine.html"; has '<p>fin</p>' "$game/build/Mine.html"; has 'à regarder' "$game/build/Mine.html"
  equal "public pages without the key" 3 "$(asked 'GET [^ ]* key=false')"
  equal "questions" 11 "$(asked 'POST [^ ]* key=true')"
  equal "only reads" 14 "$(control "$url/_test/log" | grep -oE '(GET|POST /analytics-query-api/v1/universes/777/metrics|PUT|PATCH|DELETE) ?' | wc -l)"

  # Same answers, same bytes; the part of the page is there once.
  cp -r "$game/build" "$work/first"; run 0 "$game"; diff -r "$work/first" "$game/build"
  # After a new `studio make`, the last figures come back without Roblox.
  cp "$work/before/"* "$game/build/"; reset; KEY= URL=http://example.com run 0 "$game" --offline
  diff -r "$work/first" "$game/build"; equal "offline" 0 "$(asked GET)"

  # Without a key: the public figures, and a clear note.
  fresh; KEY= run 0 "$game"; js 'o.roblox.now.length===5 && o.roblox.figures.length===0 && o.roblox.note.includes("ROBLOX_API_KEY")'
  equal "no question without a key" 0 "$(asked analytics)"

  # Around a version: the seven days up to this one, and the seven before.
  fresh; day="$(date -u -d '5 days ago' +%F)"; run 0 "$game" --until "$day" --days 7
  js "o.roblox.to==='$day' && f('DailyActiveUsers').to==='$day' && f('ForwardD1Retention').to==='$day'"
  fresh; run 0 "$game" --days 14; js 'o.roblox.figures.length===11 && f("DailyRevenue").before===2800'
  fresh; run 0 "$game" --until 2026-01-31; js 'o.roblox.figures.length===8 && o.roblox.note.includes("28 jours")'
  run 2 "$game" --until "$(date -u +%F)"; has 'dernier jour complet'

  # Long computations, and a game still too small.
  fresh; config '{"polls":2}'; run 0 "$game"; js 'o.roblox.figures.length===11'; equal "asked again" 22 "$(asked 'GET /analytics')"
  fresh; config '{"empty":"DailyRevenue"}'; run 0 "$game"; js 'o.roblox.empty.join()==="DailyRevenue" && o.roblox.figures.length===10'
  has 'Pas encore de données : Revenus de la période' "$game/build/Mine.html"

  # A game without a page or a place yet.
  rm -r "$game/build"; printf 'name Mine\n' > "$game/studio.game"
  run 2 "$game"; has 'Place ID'
  run 0 "$game" 123456; js 'o.files.join()==="build/stats.json,build/metrics.json"'
else
  # Words of the order
  for bad in "--days 0" "--days 15" "--days x" "--until 2026-02-30" "--until hier" "--what" "12 13"; do
    # shellcheck disable=SC2086
    run 2 "$game" $bad; has '"ok":false'
  done
  run 2 "$work/nothing"; has "n'est pas un jeu"
  run 2 "$game" 999; has 'suit la place 123456'
  run 2 "$game" --offline; has 'aucun chiffre gardé'
  KEY='a b' run 2 "$game"; has 'clé valide'
  for bad in http://example.com http://127.0.0.1:80@example.com https://127.0.0.1:80 ''; do URL="$bad" run 2 "$game"; has 'STUDIO_ROBLOX_URL'; done
  equal "silence so far" 0 "$(asked key=)"
  printf '{"a":' > "$game/build/metrics.json"; run 2 "$game"; has 'abîmé'; equal "nothing asked" 0 "$(asked key=)"; fresh

  # Refusals
  KEY=other run 2 "$game"; has 'Clé refusée'; js 'o.roblox.now.length===5 && o.roblox.figures.length===0 && o.roblox.missing.length===1'
  equal "one refused question is enough" 1 "$(asked 'POST /analytics')"
  has 'Clé refusée' "$game/build/Mine.html"; fresh
  printf 'name Mine\nplace 403403\n' > "$game/studio.game"; run 2 "$game"; has 'universe.analytics:read'; has 'No access with ***'; fresh
  printf 'name Mine\nplace 5\n' > "$game/studio.game"; run 2 "$game"; has "n'existe pas"; kept "unknown place"; fresh
  printf 'name Mine\nplace 123456\n' > "$game/studio.game"
  fault '{"at":"DailyRevenue","status":400,"body":"{\"error\":{\"code\":2001,\"message\":\"<script>no</script>\"}}"}'
  run 2 "$game"; js 'o.roblox.figures.length===10 && o.roblox.missing[0].id==="DailyRevenue"'
  has '&lt;script&gt;' "$game/build/Mine.html"; hasnt '<script>' "$game/build/Mine.html"; fresh
  fault '{"at":"DailyRevenue","status":200,"body":"{\"done\":true,\"error\":{\"code\":1,\"message\":\"Too big\"}}"}'
  run 2 "$game"; has 'Too big'; js 'o.roblox.figures.length===10'; fresh
  fault '{"at":"/universe","status":302,"headers":{"location":"http://example.com/"}}'; run 2 "$game"; has 'pas été suivie'; kept "redirect"; fresh

  # Too many requests
  fault '{"at":"DailyActiveUsers","times":2,"status":429,"headers":{"retry-after":"1"}}'
  run 0 "$game"; equal "asked until accepted" 3 "$(asked DailyActiveUsers)"; fresh
  fault '{"at":"DailyActiveUsers","status":429,"headers":{"retry-after":"3600"}}'
  run 2 "$game"; has 'Réessayez dans 3600 s'; equal "stops there" 1 "$(asked 'POST /analytics')"; fresh
  fault '{"at":"votes","status":503}'; run 0 "$game"; fresh
  fault '{"at":"votes","status":500}'; run 2 "$game"; has 'en panne'; js 'o.roblox.now.length===3 && o.roblox.figures.length===11'; fresh

  # Slow, cut, strange
  fault '{"at":"DailyActiveUsers","wait":4}'; began=$SECONDS; WAIT=2 run 2 "$game"; has "à temps"; has 'trop lent'; (( SECONDS - began < 6 )); js 'o.roblox.now.length===5'; fresh
  config '{"polls":1000}'; WAIT=3 run 2 "$game"; has 'trop lent'; fresh
  fault '{"at":"DailyActiveUsers","cut":true}'; run 2 "$game"; has 'coupée'; js '!f("DailyActiveUsers") && o.roblox.figures.length===10'; fresh
  fault '{"at":"/universe","cut":true}'; run 2 "$game"; has 'coupée'; kept "cut"; fresh
  for body in '' '[]' '{}' 'null' '{\"done\":true}' '{\"done\":false,\"path\":\"v1/universes/1/operations/metrics/x\"}' '{\"done\":false,\"path\":\"v1/universes/777/operations/metrics/../../x\"}' \
    '{\"done\":true,\"response\":{\"values\":[{\"dataPoints\":[{\"time\":\"hier\",\"value\":1}]}]}}' '{\"done\":true,\"response\":{\"values\":[{},{}]}}'; do
    fault "{\"at\":\"DailyActiveUsers\",\"status\":200,\"body\":\"$body\"}"
    run 2 "$game"; has 'incompréhensible'; js 'o.roblox.missing[0].id==="DailyActiveUsers" && o.roblox.figures.length===10'; fresh
  done
  fault '{"at":"/v1/games","status":200,"body":"{\"data\":[{\"id\":1,\"visits\":5}]}"}'; run 2 "$game"; has 'incompréhensible'; fresh

  # No curl, then no server at all
  mkdir "$work/none"; PROGRAM="$root/build/bloodstudio-stats"
  code=0; PATH="$work/none" ROBLOX_API_KEY="$key" STUDIO_ROBLOX_URL="$url" "$PROGRAM" stats "$game" > "$work/out" || code=$?
  equal "no curl" 2 $code; has 'Installez curl'; kept "no curl"; PROGRAM=
  kill "$server"; wait "$server" 2>/dev/null || true; server=
  run 2 "$game"; has 'injoignable'; kept "no server"
fi

# The key never shows, neither in an answer, an argument nor a file.
for place in "$work/shown.log" "$work/args.log" "$work/tmp" "$game"; do
  ! grep -rqF -- 'signs%5f3a' "$place" || { echo "the key is in $place" >&2; exit 1; }
done
echo "studio stats, $STATS_GROUP: ok"
