#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The hard bench of the converters (docs/CONVERSION.md). Usage: run.sh [COUNT]
# COUNT: generated programs, and as many damaged ones (2000). A stage that nobody
# has written yet is named, and is not a success.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH"
for tool in blood lune; do
  command -v "$tool" >/dev/null || { echo "Missing $tool: run bash tools/cloud-setup.sh" >&2; exit 2; }
done
count="${1:-2000}"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
bash "$here/build.sh" || { echo "the converters do not compile" >&2; exit 1; }
bench="$root/build/convbench"
cd "$here"
mapfile -t files < <(find corpus -name '*.luau' | LC_ALL=C sort)
mapfile -t hand < <(find hand -name '*.blood' | LC_ALL=C sort)
mapfile -t refused < <(find refused -type f | LC_ALL=C sort)
[[ ${#files[@]} -ge 60 ]] || { echo "only ${#files[@]} corpus files" >&2; exit 1; }

# Seeds FROM to TO. After a crash, go on with the next seed: the record without END
# is the proof. A stuck program is stopped, and is a crash too.
span() { # VERB FROM TO OUT [FILE…]
  local verb="$1" from="$2" to="$3" out="$4" last code crashes=0
  shift 4
  : >"$out"
  while [[ $from -lt $to ]]; do
    code=0
    timeout 60 "$bench" "$verb" "$from" "$to" "$@" >"$out.part" 2>>"$out.err" || code=$?
    cat "$out.part" >>"$out"
    [[ $code -eq 0 ]] && break
    last="$(grep -a "^TRY $verb [0-9]*$" "$out.part" | tail -1 | cut -d' ' -f3)"
    echo "$verb ${last:-?}: exit status $code" >>"$out.crash"
    crashes=$((crashes + 1))
    [[ -n "$last" && $crashes -lt 25 ]] || break
    printf '\n' >>"$out"
    from=$((last + 1))
  done
}
# One file or one shape at a time would be slow: only a crash asks for it.
plain() { # OUT COMMAND…
  local out="$1" code=0
  shift
  timeout 60 "$bench" "$@" >"$out" 2>"$out.err" || code=$?
  [[ $code -eq 0 ]] || echo "$1: exit status $code" >>"$out.crash"
}

"$bench" settings 3000 >"$work/settings.luau"
"$bench" programs 0 200 | cmp - <("$bench" programs 0 200) || { echo "the bench is not deterministic" >&2; exit 1; }

judged=()
judge() { # NAME ARGS…
  local name="$1"
  shift
  lune run judge/judge "$@" >"$work/$name.log" 2>&1
}
part() { span "$1" "$2" "$3" "$work/$1-$2" "${@:4}"; judge "$1-$2" "$work/$1-$2"; }
quarter=$(((count + 3) / 4))
corpus() { plain "$work/corpus" files "${files[@]}" "$work/settings.luau"; judge corpus "$work/corpus" --sources "${files[@]}"; }
rest() {
  local bad=0
  plain "$work/depth" depth; judge depth "$work/depth" || bad=1
  plain "$work/extraits" lines extraits.txt; judge extraits "$work/extraits" || bad=1
  plain "$work/hand" blood "${hand[@]}"; lune run judge/hand "$work/hand" >"$work/hand.log" 2>&1 || bad=1
  plain "$work/refused" files "${refused[@]}"; lune run judge/refused "$work/refused" >"$work/refused.log" 2>&1 || bad=1
  return "$bad"
}
# Four at a time, as many as the usual machine has cores.
code=0
batch() { local job; for job in "${judged[@]}"; do wait "$job" || code=1; done; judged=(); }
corpus & judged+=($!)
rest & judged+=($!)
part changed 0 "$count" & judged+=($!)
batch
for verb in programs damaged; do
  for i in 0 1 2 3; do
    if [[ $verb == damaged ]]; then set -- "${files[@]}"; else set --; fi
    part "$verb" $((i * quarter)) $(((i + 1) * quarter)) "$@" & judged+=($!)
  done
  batch
done

lune run judge/report "$work" || code=1
"$bench" speed "$work/settings.luau" | lune run judge/speed || code=1
cat "$work"/*.crash 2>/dev/null && { sort -u "$work"/*.err | head -20; code=1; }
[[ $code -eq 0 ]] && echo "converters: finished in ${SECONDS} s" || echo "converters: FAILED in ${SECONDS} s" >&2
exit "$code"
