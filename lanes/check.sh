#!/bin/sh
set -eu
cd "$(dirname "$0")"
data=${1:-../sample}
case $data in /*) ;; *) data="$(pwd)/$data";; esac
cc=${CC:-gcc}
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
export ASAN_OPTIONS=detect_leaks=0
for mode in native safe; do
  if [ "$mode" = native ]; then
    set -- -O3
  else
    set -- -O1 -g -fno-omit-frame-pointer -fno-pie -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all
  fi
  for prog in charts/check alignment/align alignment/signed crossing/cover crossing/fuzz; do
    "$cc" -std=gnu11 -Wall -Wextra -Werror "$@" "$prog.c" -lm -o "$dir/${prog##*/}"
  done
  "$dir/check" > "$dir/chart"; cmp charts/expected.txt "$dir/chart"
  "$dir/fuzz"
  "$dir/signed" > "$dir/sign"; cmp alignment/signed.csv "$dir/sign"
  mkdir "$dir/$mode"
  if [ "$mode" = native ] || [ "${FULL_SAN:-0}" = 1 ]; then
    "$dir/align" "$dir/$mode" >"$dir/layers"
    cmp alignment/layers.csv "$dir/layers"
    sh summarize.sh "$dir/cover" "$dir/$mode" "$dir/layers" >"$dir/budgets"
    cmp crossing/budgets.csv "$dir/budgets"
  else
    "$dir/align" "$dir/$mode" quick >"$dir/quick"
    for f in "$dir/$mode"/*.txt; do cmp "$dir/native/${f##*/}" "$f"; done
    sh summarize.sh "$dir/cover" "$dir/$mode" "$dir/quick" >"$dir/budgets"
    awk -F, 'NR==1 || $2<=12' crossing/budgets.csv >"$dir/subset"
    cmp "$dir/subset" "$dir/budgets"
  fi
  for row in "0 1 2" "1 0" "4294967296 0 0"; do
    echo "$row" >"$dir/bad"
    if "$dir/cover" 9 2 "$dir/bad" 2>/dev/null; then exit 2; fi
  done
  printf '7 0 1\n4 0 1\n4 1 0\n0 1 1\n' >"$dir/test"
  "$dir/cover" 9 2 "$dir/test" >"$dir/dups"
  grep -q '^4,3,2,' "$dir/dups"
  echo "$mode chart, signed, alignment and coverage checks passed"
done
sh sc3/check.sh
sh moonshot/check.sh "$data"
if command -v lean >/dev/null 2>&1; then
  lean crossing/Layer.lean
else
  echo "Lean unavailable. Skipped the proof replay." >&2
fi
