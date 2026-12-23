#!/bin/sh
# Usage: sh fast/check_ring.sh /path/to/Forge_2560/ca/grid.bin
set -eu
grid=$(realpath "$1")
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
build() { gcc -std=gnu11 -march=native -Wall -Wextra -Werror -fopenmp "$@"; }
build -O3 ring_check.c -o "$d/test"
"$d/test"
build -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie ring_check.c -o "$d/san"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$d/san"
build -O3 ring_fast.c -o "$d/run"
expect() {
  code=0
  OMP_NUM_THREADS=3 "$d/run" "$d/test.bin" >"$d/out" 2>"$d/err" || code=$?
  test "$code" -eq "$1" && test ! -s "$d/out" && grep -F "$2" "$d/err" || exit 1
}
: >"$d/test.bin"
expect 2 'expected immutable'
cp "$grid" "$d/test.bin"
printf '\004' | dd of="$d/test.bin" bs=1 count=1 conv=notrunc status=none
expect 2 'invalid transition rule=0 index=0'
cp "$grid" "$d/test.bin"
flag=$(od -An -tu1 -j64 -N1 "$grid")
printf "\\$(printf '%03o' "$((flag ^ 1))")" | dd of="$d/test.bin" bs=1 seek=64 count=1 conv=notrunc status=none
expect 1 'mismatch rule=0 site=0'
