#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cc=${CC:-gcc}
"$cc" -std=c11 -Wall -Wextra -Werror -O3 check.c -o "$tmp/fast"
"$tmp/fast" >"$tmp/new"
cmp expected.txt "$tmp/new"
"$cc" -std=c11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined \
    -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie check.c -o "$tmp/safe"
ASAN_OPTIONS=detect_leaks=0 "$tmp/safe" >"$tmp/safe.txt"
cmp "$tmp/new" "$tmp/safe.txt"
cat "$tmp/new"
