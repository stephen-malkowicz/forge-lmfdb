#!/bin/sh
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
export ASAN_OPTIONS=detect_leaks=0:exitcode=86 UBSAN_OPTIONS=halt_on_error=1:exitcode=87
san() {
    "${CC:-cc}" -std=gnu17 -Werror -Wall -Wextra -Wno-unused-function -I../fast \
        -I../lanes/crossing -g -O1 -fsanitize=address,undefined \
        -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie "$@"
}
bad() {
    rc=0
    "$@" >/dev/null 2>&1 || rc=$?
    test "$rc" = 2
}
san selector_check.c -lgmp -o "$d/selector_check"
san rows_check.c gates.c -lgmp -o "$d/rows_check"
san native_check.c -lgmp -o "$d/native_check"
san prefix.c prefix_check.c -lm -o "$d/prefix_check"
san prefix.c prefix_main.c -o "$d/prefix"
san gateaudit.c gates.c -o "$d/gateaudit"
# Four gates: compute 2 twice, then two copies of 4. Outputs 4 and 5.
printf 'FG01\004\0\0\0\001\0\0\0\001\0\0\0' >"$d/g"
for i in 1 1 0 1 1 0 2 2 1 3 3 1 4 5; do
    printf "\\00$i\\0\\0\\0" >>"$d/g"
done
for x in . "$d"; do
    "$x/native_check"
    "$x/selector_check"
    "$x/rows_check"
    "$x/rows_check" packed-groups >"$d/word.fg"
    "$x/gateaudit" "$d/word.fg" 2000 16 >"$d/word.audit"
    jq -se '.[1].feasible==0 and .[2].feasible>0 and .[2].gates<.[0].gates' "$d/word.audit" >/dev/null
    "$x/prefix_check"
    "$x/prefix_check" seeds 16 >"$d/col" 2>"$d/counts"
    test "$(cat "$d/counts")" = '3030 1511'
    "$x/prefix" 16 3030 "$d/col" >"$d/p"
    "$x/prefix" 16 3030 "$d/col" reference >"$d/ref"
    cmp "$d/p" "$d/ref"
    grep -q '^0,2283121,2281610,above$' "$d/p"
    grep -q '^16,1511,0,below$' "$d/p"
    bad "$x/prefix" 16 1500 "$d/col"
    bad "$x/prefix" 16 3030 "$d/col" sorted
    printf x >"$d/odd"
    bad "$x/prefix" 16 3030 "$d/odd"
    "$x/gateaudit" "$d/g" 2 2 >"$d/a"
    jq -se 'length==3 and .[0].gates==4 and .[1].gates==2 and
        .[1].shared==2 and .[1].merged==2 and .[2].feasible>0' "$d/a" >/dev/null
    bad "$x/gateaudit" "$d/col" 2 3
    head -c 68 "$d/g" >"$d/short"
    bad "$x/gateaudit" "$d/short" 2 3
    cp "$d/g" "$d/bad"
    printf '\177' | dd of="$d/bad" bs=1 seek=16 conv=notrunc status=none
    bad "$x/gateaudit" "$d/bad" 2 3
    echo "prefix and gate CLI checks passed in $x"
done
