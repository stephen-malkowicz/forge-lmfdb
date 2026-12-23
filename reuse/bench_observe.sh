#!/bin/sh
# Run after make -C fast. Supply a built fast/ as first argument if needed.
set -eu
cd "$(dirname "$0")"
fast=$(cd "${1:-../fast}" && pwd)
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror -O3 observe.c -o "$d/observe"
cd "$d"
"$fast/scale"
"$fast/forge.fast" pack test.lfm page-*.json
measure() {
    mode=$1
    shift
    set -- "$@" "$fast/forge.fast" count test.lfm 3 8 200000
    "$fast/watch" run "$mode" "$@" >out 2>outer
    jq -e '.count==5000 and .rows==10000' out >/dev/null
    if [ "$mode" = direct ]; then
        cp outer inner
    else
        tail -n1 obs >inner
        rm obs
    fi
    jq -sc --argjson i "$i" '
      {trial:$i,mode:.[0].label,wall_ns:.[0].wall_ns,
       scan_ns:.[2].scan_ns,monitor_cpu_ns:.[1].monitor_cpu_ns,
       samples:(if .[0].label=="direct" then 0 else .[1].thread_samples end),
       read_bytes:.[1].read_bytes,major:.[1].major,
       image:.[2].image_sha256}' outer inner out
}
i=0
while [ "$i" -lt 8 ]; do
    case $((i%4)) in
        0) order='direct summary process threads';;
        1) order='summary process threads direct';;
        2) order='process threads direct summary';;
        3) order='threads direct summary process';;
    esac
    for mode in $order; do
        case $mode in
            direct) measure direct;;
            summary) measure summary ./observe obs lf;;
            process) measure process ./observe --ms 20 obs lf;;
            threads) measure threads ./observe --ms 20 --tasks obs lf;;
        esac
    done
    i=$((i+1))
done
