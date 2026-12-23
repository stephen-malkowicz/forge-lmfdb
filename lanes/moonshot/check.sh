#!/bin/sh
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
sample=${1:-"$here/../../sample"}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
(cd "$sample" && sha256sum --quiet -c SHA256SUMS)
jq -r '.data[] | (.label, .positive_zeros[], .dirichlet_coefficients[])' \
    "$sample/zeta.json" "$sample/dirichlet5.json" > "$work/rows"
cc=${CC:-gcc}
set -- -std=c17 -Wall -Wextra -Werror "$here/spectrum.c" -lm
"$cc" -O3 "$@" -o "$work/run"
"$work/run" "$work/rows" > "$work/native"
cat "$work/native"
"$cc" -O1 -g -fno-omit-frame-pointer -fno-pie -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all "$@" -o "$work/san"
ASAN_OPTIONS=detect_leaks=0 "$work/san" "$work/rows" > "$work/checked"
cmp "$work/native" "$work/checked"
