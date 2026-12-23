#!/usr/bin/env bash
# Run from anywhere. Optionally supply the path to lanes/alignment.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
src=${1:-"$here/../lanes/alignment"}
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export LC_ALL=C
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
cc=${CC:-gcc}
common=(-std=gnu11 -Wall -Wextra -Werror -I"$src")
opt=(-O3 -march=native)
san=(-O1 -g -fno-omit-frame-pointer -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all)
"$cc" "${common[@]}" "${opt[@]}" "$src/align.c" -o "$tmp/ref"
"$cc" "${common[@]}" "${opt[@]}" "$here/align_fast.c" -o "$tmp/fast"
"$cc" "${common[@]}" "${san[@]}" "$here/align_fast.c" -o "$tmp/safe"
"$cc" "${common[@]}" "${san[@]}" "$here/align_fuzz.c" -o "$tmp/fuzz"
"$tmp/fuzz"
for mode in quick full; do
  args=()
  if [[ $mode = quick ]]; then args=(quick); fi
  for bin in ref fast safe; do
    dest="$tmp/$mode-$bin"
    mkdir "$dest"
    TIMEFORMAT="$mode $bin wall %3R user %3U system %3S"
    time FORGE_TRACE=1 "$tmp/$bin" "$dest" "${args[@]}" >"$dest.csv"
    if [[ $bin != ref ]]; then
      cmp "$tmp/$mode-ref.csv" "$dest.csv"
      diff -qr "$tmp/$mode-ref" "$dest"
    fi
  done
done
cmp "$src/layers.csv" "$tmp/full-fast.csv"
echo 'Both modes agree byte for byte with the reference, including all pair files.'
