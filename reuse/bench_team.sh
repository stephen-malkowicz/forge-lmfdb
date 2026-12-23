#!/bin/sh
# Replay the private Forge 2560 grid only on hosts with AVX-512F/BW/VBMI.
# Usage from repo root: sh reuse/bench_team.sh /path/to/Forge_2560/ca
set -eu
ca=$(cd "$1" && pwd)
cd "$(dirname "$0")"
fast=$(cd "${2:-../fast}" && pwd)
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
"${CC:-cc}" -std=c17 -O3 -Wall -Wextra -Werror observe.c -o "$d/observe"
"${CC:-cc}" -std=gnu11 -O3 -march=native -fopenmp "$fast/ring_fast.c" -o "$d/ring"
export OMP_DYNAMIC=false OMP_NUM_THREADS=6
unset OMP_PROC_BIND OMP_PLACES GOMP_CPU_AFFINITY GOMP_SPINCOUNT
for key in default passive passive default default passive; do
    if [ "$key" = default ]; then
        unset OMP_WAIT_POLICY
    else
        export OMP_WAIT_POLICY=PASSIVE
    fi
    "$d/observe" --ms 20 --tasks "$d/profile" "$key" "$d/ring" "$ca/grid.bin" >"$d/check"
    cmp "$d/check" "$ca/final/ring.txt"
    jq -sc -f observe.jq "$d/profile"
    rm "$d/profile"
done
