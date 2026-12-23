#!/bin/sh
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cc=${CC:-cc}
build() {
    "$cc" -std=c17 -Wall -Wextra -Werror -Wpedantic -I../fast -I../reuse \
        batch.c batch_check.c ../reuse/gates.c "$@"
}
"$cc" -std=c17 -O3 -I../fast ../reuse/rows_check.c ../reuse/gates.c -lgmp -o "$d/rows"
"$d/rows" packed-groups >"$d/p"
"$d/rows" groups >"$d/g"
build -O3 -o "$d/native"
"$d/native" "$d/p" "$d/g" check
build -DFG_NO_SIMD -O3 -o "$d/portable"
"$d/portable" "$d/p" "$d/g" check
build -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
      -fno-omit-frame-pointer -no-pie -o "$d/san"
ASAN_OPTIONS=detect_leaks=0 "$d/san" "$d/p" "$d/g" check
if [ "${BENCH:-0}" = 1 ]; then "$d/native" "$d/p" "$d/g"; fi
