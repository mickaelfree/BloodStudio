#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Play small existing games without Roblox. Each play runs twice and must give the
# same bytes. `X.errors` lists the errors that `X.play` must report, one per line.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$PATH"
test -x "$root/build/bloodstudio-luau" || { echo "build/bloodstudio-luau is missing: run make game-tools" >&2; exit 1; }
bash "$here/build.sh"
player="$root/build/simplayer" luau="$root/build/bloodstudio-luau"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

one() { # GAME PLAY
  local name out
  name="$(basename "$1")-$(basename "$2" .play)"
  out="$tmp/$name"
  { bash "$here/play.sh" "$1" "$2" "$out" && bash "$here/play.sh" "$1" "$2" "$out.again"; } ||
    { echo "FAIL $name: the program stopped"; cat "$out"; return 1; }
  cmp "$out" "$out.again" && cmp "$out.parts" "$out.again.parts" || { echo "FAIL $name: two plays differ"; return 1; }
  local expected="${2%.play}.errors" count=0
  if test -f "$expected"; then
    count="$(grep -c . "$expected")"
    while IFS= read -r line; do
      grep -qF "@error $line" "$out" || { echo "FAIL $name: missing error: $line"; cat "$out"; return 1; }
    done <"$expected"
  fi
  local verdict
  verdict="$("$player" verdict "$out")"
  case "$verdict" in
    "finished=true errors=$count "*"failed=") echo "ok   $name  $verdict" ;;
    *) echo "FAIL $name  $verdict"; cat "$out"; return 1 ;;
  esac
}

jobs=()
for game in "$here"/games/*/; do
  for play in "$game"play/*.play; do one "${game%/}" "$play" & jobs+=($!); done
done
bad=0
for job in "${jobs[@]}"; do wait "$job" || bad=1; done
test "$bad" -eq 0

# A new game has its own engine: the same orders give the same answers.
studio="$root/build/studio"
test -x "$studio" || { echo "build/studio is missing: run make game-tools" >&2; exit 1; }
"$studio" new "$tmp/Fresh" >/dev/null
cat >"$tmp/Fresh/code/server/Ends.blood" <<'BLOOD'
//! luau
namespace ends

pub fn main() {
    let Players = game.GetService("Players")
    let store = game.GetService("DataStoreService").GetDataStore("Ends")
    Players.PlayerAdded.Connect({ player =>
        let policy = game.GetService("PolicyService").GetPolicyInfoForPlayerAsync(player)
        print("restricted", player.Name, policy.ArePaidRandomItemsRestricted)
        let begun = os.clock()
        let (ok, _) = pcall({ => store.SetAsync(player.Name, 1) })
        print("saved", player.Name, ok, math.round(os.clock() - begun))
    })
    game.BindToClose({ =>
        task.wait(2)
        print("closed with", luau.len(Players.GetPlayers()))
    })
    game.BindToClose({ => if luau.len(Players.GetPlayers()) == 2 { task.wait(60) } })
}
BLOOD
rm "$tmp"/Fresh/play/*
cat >"$tmp/Fresh/play/Ends.play" <<'PLAY'
policy Ana ArePaidRandomItemsRestricted true
datastore fail 1
join Ana
expect-log restricted Ana true
expect-log saved Ana false 0
datastore slow 3
join Bob
wait 4
expect-log restricted Bob false
expect-log saved Bob true 3
close
wait 32
expect-log closed with 2
expect-log warn: BindToClose was not finished after 30 seconds, the server stopped
PLAY
printf 'join Cid\nexpect-log restricted Cid false\n' >"$tmp/Fresh/play/Stop.play"
"$studio" play "$tmp/Fresh" >"$tmp/fresh" || { echo "FAIL a new game"; cat "$tmp/fresh"; exit 1; }
grep -q 'closed with 1' "$tmp/fresh" || { echo "FAIL a new game: BindToClose was not called at the end"; cat "$tmp/fresh"; exit 1; }
echo "ok   a new game"

# Repeated actions and given money, in both engines. A wrong name is an error.
"$studio" new "$tmp/Given" >/dev/null
printf 'join Ana\ngive Ana Coins 1\nrepeat 2 wait 1\nexpect-stat Ana Coins 1\ntouch Ana Coin0\nrepeat 1 touch Ana Coin1\nexpect-log Ana wins\n' >"$tmp/Given/play/Win.play"
"$studio" play "$tmp/Given" >"$tmp/given" || { echo "FAIL give in the small engine"; cat "$tmp/given"; exit 1; }
printf '//! luau\nnamespace other\n\npub fn main() {\n    print("other")\n}\n' >"$tmp/Given/code/server/Other.blood"
"$studio" play "$tmp/Given" >"$tmp/given" || { echo "FAIL give in the whole engine"; cat "$tmp/given"; exit 1; }
"$studio" add "$tmp/Given" monnaie >/dev/null
printf 'datastore slow 5\njoin Ana\ngive Ana Cash 5\nwait 9\ngive Ana Rubies 5\ngive Ana Cash 5\nexpect-stat Ana Cash 55\n' >"$tmp/Given/play/Monnaie.play"
"$studio" play "$tmp/Given" >"$tmp/given" && { echo "FAIL give before the money is loaded"; cat "$tmp/given"; exit 1; }
grep -q 'the money of Ana is not loaded yet' "$tmp/given" && grep -q 'Ana has no money and no score named Rubies' "$tmp/given" && grep -q '"stat Cash = 55 (found 55)"' "$tmp/given" || { echo "FAIL the reasons of give"; cat "$tmp/given"; exit 1; }
echo "ok   repeat and give"

# A big game near the limit still runs in time. Over the limit, the reason is clear.
"$player" large 40000 10 >"$tmp/big.luau"
"$luau" --game <"$tmp/big.luau" >"$tmp/big.parts" 2>"$tmp/big"
grep -q '^@end 0 40000 0$' "$tmp/big"
"$player" large 100 600 >"$tmp/code.luau"
"$luau" --game <"$tmp/code.luau" >"$tmp/big.parts" 2>"$tmp/big"
grep -q '^@end 0 100 0$' "$tmp/big"
"$player" large 100 1300 >"$tmp/huge.luau"
"$luau" --game <"$tmp/huge.luau" >"$tmp/big.parts" 2>"$tmp/big"
grep -q '^@end 1 0 0$' "$tmp/big"
grep '^@error this game is too big for the simulator: .* Biggest scripts: ServerScriptService/Script' "$tmp/big"
echo "existing games test passed"
