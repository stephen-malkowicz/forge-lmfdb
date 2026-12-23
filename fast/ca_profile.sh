#!/bin/sh
# Usage: sh fast/ca_profile.sh /path/to/Forge_2560/ca [threads]
# Requires the user's immutable original Forge_2560 inputs, Linux x86-64 VBMI.
set -eu
r=$(cd "$(dirname "$0")" && pwd)
src=$(cd "$1" && pwd)
threads=${2:-3}
case "$threads" in 1|2|3|4|5|6|7|8|9|1[0-6]) ;; *) exit 2;; esac
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cp "$src"/old.case "$d/"
cd "$d"
mkdir final
"$r/watch" host
for name in cellular ring solve verify ring_fast; do
  dir=$src
  if [ "$name" = ring_fast ]; then dir=$r; fi
  gcc -O3 -march=native -std=gnu11 -fopenmp "$dir/$name.c" -o "$name"
done
export OMP_DYNAMIC=false OMP_NUM_THREADS=$threads
run() {
  label=$1
  shift
  if "$r/watch" run "$label" "$@" 2>log; then
    tail -n1 log | jq -ce 'select(.code==0)' >&3
  else
    cat log >&2
    exit 1
  fi
}
exec 3>&1
run generate ./cellular >grid.csv
cmp grid.bin "$src"/grid.bin
cmp grid.csv "$src"/grid.csv
for name in ring ring_fast; do
  run "$name" "./$name" >"$name.txt"
  cmp "$name.txt" "$src"/final/ring.txt
done
x=final/L330-4
run solve ./solve 2560 330 2120 4 5 240 "$x.case" >"$x.log"
run verify ./verify "$x.case" >"$x.case.tails"
for ext in case log case.tails; do cmp "$x.$ext" "$src/$x.$ext"; done
printf '{"event":"comparison","threads_requested":%d,"all_equal":true}\n' "$threads"
