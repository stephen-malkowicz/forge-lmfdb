#!/bin/sh
set -eu
cd "$(dirname "$0")"
fast=${FAST:-../fast}
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
build() {
  "${CC:-cc}" -std=c17 -Wall -Wextra -Werror -Wpedantic -I"$fast" \
    gates.c "$fast/stage.c" "$@"
}
build -O3 -march=native gates_check.c -lgmp -o "$d/check"
"$d/check"
build -O1 -g -no-pie -fno-omit-frame-pointer -fsanitize=address,undefined \
  -fno-sanitize-recover=all gates_check.c -lgmp -o "$d/san"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$d/san"
if [ "${BENCH:-0}" = 1 ]; then
  build -O3 -march=native gates_bench.c -o "$d/bench"
  "$d/bench"
fi
