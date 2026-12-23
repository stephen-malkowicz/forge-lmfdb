#!/usr/bin/env bash
# Usage: bash fast/check_range.sh [IMAGE.lfm [src]]
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
src=${2:-"$here/../src"}
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export LC_ALL=C
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
cc=${CC:-gcc}
flags=(-std=c17 -Wall -Wextra -Wpedantic -Werror -fopenmp-simd -I"$src")
if [[ ${LF_ONE_VECTOR:-0} = 1 ]]; then flags+=(-DLF_ONE_VECTOR); fi
objects=("$here/range_check.c" "$here/lf_range.c" "$src/map.c" "$src/scan.c" -lcrypto -lm)
"$cc" "${flags[@]}" -O1 -g -no-pie -fsanitize=address,undefined -fno-omit-frame-pointer \
  -fno-sanitize-recover=all "${objects[@]}" -o "$tmp/safe"
"$tmp/safe"
"$cc" "${flags[@]}" -O3 -DLF_NO_AVX512 "${objects[@]}" -o "$tmp/fallback"
"$tmp/fallback"
"$cc" "${flags[@]}" -O3 -march=native "${objects[@]}" -o "$tmp/native"
"$tmp/native"
if [[ -n ${1:-} ]]; then "$tmp/native" "$1"; fi
