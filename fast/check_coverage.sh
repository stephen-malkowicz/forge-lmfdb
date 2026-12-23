#!/bin/sh
# All data are synthetic. No writes to the source tree.
set -eu
cd "$(dirname "$0")"
ref=${CROSSING:-../lanes/crossing}
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
unset FORGE_COVER_TRACE
export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}"
build() {
  "${CC:-cc}" -std=gnu11 -Wall -Wextra -Werror -I"$ref" "$@"
}
build -O3 "$ref/cover.c" -o "$d/old"
compare() {
  "$d/old" "$1" "$2" "$d/rows" >"$d/ref" 2>"$d/ref.err"
  "$d/new" "$1" "$2" "$d/rows" >"$d/out" 2>"$d/err"
  cmp "$d/ref" "$d/out"
  cmp "$d/ref.err" "$d/err"
}
for opt in '-O3' '-O1 -g -no-pie -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all'; do
  build $opt cov_check.c -o "$d/test"
  build $opt cover_fast.c -o "$d/new"
  "$d/test"
  : >"$d/rows"
  compare 4 1
  printf '4294967295 0 1\n0 1 0\n2 1 0\n4294967295 0 1' >"$d/rows"
  compare 1073741824 2
  for c in '0 256 150000' '0 4000000000 150000' '1 4000000000 100000' '2 128 1000'; do
    set -- $c
    "$d/test" "$@" >"$d/rows"
    compare 40 "$2"
  done
  FORGE_COVER_TRACE=1 "$d/new" 40 128 "$d/rows" >"$d/out" 2>"$d/err"
  cmp "$d/ref" "$d/out"
  tail -1 "$d/err" | jq -e '.rows==1000 and .unique==1000 and .layers==1000 and .elapsed_ns>0' >/dev/null
  for row in '1 2 0' '1 0 2' '1  0 0' '4294967296 0 0' '-1 0 0'; do
    printf '%s\n' "$row" >"$d/rows"
    for e in old new; do
      rc=0
      "$d/$e" 4 2 "$d/rows" >"$d/out" 2>"$d/$e.err" || rc=$?
      test "$rc" -eq 2 && test ! -s "$d/out" || exit 1
    done
    cmp "$d/old.err" "$d/new.err"
  done
done
