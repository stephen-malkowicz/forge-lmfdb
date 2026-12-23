#!/bin/sh
# Usage: sh fast/bench_ring.sh /path/to/Forge_2560/ca /path/to/watch
set -eu
ca=$(cd "$1" && pwd)
watch=$(realpath "$2")
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
for name in ring ring_fast; do
  src=ring_fast.c
  if [ "$name" = ring ]; then src="$ca/ring.c"; fi
  gcc -std=gnu11 -O3 -march=native -fopenmp "$src" -o "$d/$name"
done
export OMP_DYNAMIC=false
run() {
  (cd "$ca" && OMP_NUM_THREADS=$2 "$watch" run "$1_$2" "$d/$1") >"$d/out"
  cmp "$ca/final/ring.txt" "$d/out"
}
run ring 3
run ring_fast 3
run ring_fast 9
run ring 9
run ring_fast 6
run ring_fast 1
