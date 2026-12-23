#!/bin/sh
set -eu
cd "$(dirname "$0")"
export LC_ALL=C
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
sha256sum -c inputs.sha256
for mode in native sanitize; do
    case $mode in
        native) opts="-O3" ;;
        sanitize) opts="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie"
            export ASAN_OPTIONS=detect_leaks=0 ;;
    esac
    for p in hecke carry; do
        cc -std=c17 -Wall -Wextra -Werror $opts "$p.c" -o "$d/$p" -lm -lgmp
        "$d/$p" > "$d/$p.$mode"
        if [ "$mode" = native ]; then
            cat "$d/$p.$mode"
        else
            cmp "$d/$p.native" "$d/$p.sanitize"
        fi
    done
    reject() {
        rc=0
        "$d/hecke" "$1" "$2" > /dev/null 2>"$d/err" || rc=$?
        [ "$rc" = "$3" ] && grep -q '^hecke: ' "$d/err" || { cat "$d/err"; exit 1; }
    }
    : > "$d/empty"
    head -n 999 traces > "$d/short"
    { cat traces; echo 1; } > "$d/long"
    { echo 9999999999999999999999; tail -n +2 traces; } > "$d/huge"
    { printf '2\000'; tail -n +2 traces; } > "$d/nul"
    for file in empty short long huge nul; do reject "$d/$file" basis 2; done
    head -n 98 basis > "$d/missing"
    sed '1s/1 0/2 0/' basis > "$d/wrong"
    reject traces "$d/missing" 2
    reject traces "$d/wrong" 1
    echo "$mode passed"
done
