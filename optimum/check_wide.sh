#!/bin/sh
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
compile() {
    "${CC:-cc}" -Wall -Wextra -Werror -std=c17 wide.c ../reuse/prefix.c "$@"
}
compile -O3 -march=native wide_check.c -o "$d/check"
"$d/check" >&2
compile -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined \
    -fno-sanitize-recover=all -no-pie wide_check.c -o "$d/san"
ASAN_OPTIONS=detect_leaks=0 "$d/san" >&2
compile -O3 -march=native -I../lanes/crossing -Wno-unused-function \
    wide_main.c -o "$d/wide"
printf '\001\077\005\377\000\377\005\377\003\065' >"$d/input"
"$d/wide" 11 13 "$d/input" >"$d/fast" 2>"$d/log"
"$d/wide" 11 13 "$d/input" reference >"$d/control" 2>"$d/log"
cmp "$d/fast" "$d/control"
grep -q '^0,25,20,' "$d/fast"
grep -q '^11,7,2,' "$d/fast"
echo "CLI reference and Q44 output agree" >&2
if [ "${BENCH:-0}" = 1 ]; then
    compile -O3 -march=native wide_bench.c -o "$d/bench"
    "$d/bench"
fi
