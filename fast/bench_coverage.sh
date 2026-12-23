#!/bin/sh
# Emits 40 JSON objects, alternating the two executables in five trials.
set -eu
cd "$(dirname "$0")"
ref=${CROSSING:-../lanes/crossing}
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
unset FORGE_COVER_TRACE
for pair in "$ref/cover.c original" "old_profile.c profiled" "cover_fast.c fast" "cov_check.c gen"
do
 "${CC:-cc}" -std=gnu11 -Wall -Wextra -Werror -O3 -I"$ref" "${pair% *}" -o "$d/${pair##* }"
done
for c in 'dense 0 1024 2000000' 'radix 0 4000000000 2000000' 'ordered 1 4000000000 2000000' 'layered 2 4096 50000'
do
 set -- $c
 "$d/gen" "$2" "$3" "$4" > "$d/rows"
 "$d/original" 40 "$3" "$d/rows" > "$d/before" 2> "$d/ref.log"
 trial=0
 for order in 'profiled fast' 'fast profiled' 'profiled fast' 'fast profiled' 'profiled fast'; do
   trial=$((trial+1))
   for e in $order; do
     FORGE_COVER_TRACE=1 "$d/$e" 40 "$3" "$d/rows" >"$d/out" 2>"$d/meta"
     cmp "$d/before" "$d/out"
     sed -n '1p' "$d/meta" | cmp "$d/ref.log" -
     tail -1 "$d/meta" | jq -ce --arg workload "$1" --argjson trial "$trial" '.+{workload:$workload,trial:$trial}'
   done
 done
done
