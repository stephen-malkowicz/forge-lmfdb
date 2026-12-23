#!/bin/sh
# Run from make test or make deep. No generated graph replaces word.fg.
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cc=${CC:-cc}
export ASAN_OPTIONS=detect_leaks=0
export UBSAN_OPTIONS=halt_on_error=1
sanitize() {
    "$cc" -std=gnu17 -Wall -Wextra -Werror -I../fast -I../reuse \
        -g -O1 -no-pie -fno-omit-frame-pointer -fsanitize=address,undefined \
        -fno-sanitize-recover=all "$@"
}

# Explicit little-endian oracle with one full eight-lane vector and one
# scalar tail. Two gates compute 2 and 4. Ordered output labels give 4,2,1.
small_words() {
    for byte in "$@"; do printf "\\$(printf '%03o' "$byte")\000\000\000"; done
}
{
    printf FG01
    small_words 2 2 1  1 1 0  2 2 1  3 2 1
} >"$d/tiny"
{
    small_words 2 3 17
    printf '\377\377\377\377'
    small_words 11 2 4 5 6
} >"$d/moduli"
small_words 0 1 4 4 4 0 0 4 4  0 2 2 2 2 0 2 2 2  1 1 1 1 1 1 1 1 1 >"$d/expected"
# The mixed compiler has a 192-step limit. Exercise 191, 192 and 193
# products by UINT32_MAX plus an alternating chain with a shared interior.
LC_ALL=C awk '
function word(x) {printf "%c%c%c%c", x%256,int(x/256)%256,0,0}
function gate(x,y,op) {word(x);word(y);word(op);return ++id}
BEGIN {
    printf "FG01";word(831);word(3);word(2)
    id=1
    for(i=0;i<31;i++){gate(id,id,0);gate(id,1,0)}
    base=id
    for(j=1;j<=4;j++){
        z=base
        count=(j<4 ? 190+j : 193)
        for(i=0;i<count;i++){
            z=gate(z,base,j<4 || i%2==0)
            if(j==4 && i==96) middle=z
        }
        stop[j]=z
    }
    for(j=1;j<=4;j++)word(stop[j])
    word(middle)
}' >"$d/edge"
: >"$d/empty"
printf '\003' >"$d/short"
small_words 0 >"$d/zero"
small_words 2 3 7 11 2 4 5 6 1 >"$d/badlast"
head -c 16 "$d/tiny" >"$d/truncated"
cp "$d/tiny" "$d/padded"
small_words 1 >>"$d/padded"
ln -s tiny "$d/link"
for entry in magic:0 op:24 operand:28 pointer:40; do
    graph="$d/${entry%:*}"
    cp "$d/tiny" "$graph"
    printf '\377' | dd of="$graph" bs=1 seek="${entry#*:}" conv=notrunc 2>/dev/null
done
reject() {
    rc=0
    "$@" >"$d/out" 2>"$d/err" || rc=$?
    if [ "$rc" -ne 2 ] || [ -s "$d/out" ]; then
        echo "Expected rejection with exit 2 and no output for $* (got $rc)" >&2
        cat "$d/err" >&2
        exit 1
    fi
}
check_run() {
    tool=$1
    for mode in mixed plain binary scalar; do
        "$tool" "$d/tiny" "$d/moduli" "$mode" >"$d/out" 2>"$d/log"
        cmp "$d/out" "$d/expected"
        jq -e --arg mode "$mode" '.mode==$mode and .moduli==9 and .outputs==3
              and .gates==2 and .steps>0 and .slots>0
              and (.map_ns+.prepare_ns+.run_ns+.write_close_ns==.total_ns)' "$d/log" >/dev/null
        "$tool" word.fg "$d/moduli" "$mode" >"$d/$mode" 2>"$d/log"
        cmp "$d/mixed" "$d/$mode"
        "$tool" "$d/edge" "$d/moduli" "$mode" >"$d/e.$mode" 2>"$d/log"
        cmp "$d/e.mixed" "$d/e.$mode"
        if [ "$mode" = mixed ]; then jq -e '.runs>0' "$d/log" >/dev/null; fi
    done
    "$tool" word.fg "$d/moduli" >"$d/default" 2>"$d/log"
    cmp "$d/default" "$d/mixed"
    for name in zero badlast empty short; do reject "$tool" word.fg "$d/$name"; done
    for name in empty short link truncated padded magic op operand pointer; do
        reject "$tool" "$d/$name" "$d/moduli"
    done
    reject "$tool" "$d/tiny" "$d/moduli" unknown
    reject "$tool" "$d/tiny"
    if [ -c /dev/full ]; then
        rc=0
        "$tool" "$d/tiny" "$d/moduli" >/dev/full 2>"$d/log" || rc=$?
        test "$rc" -eq 1 && grep -q 'output' "$d/log" || exit 1
    fi
    echo "fg-run 4 modes, exact residues, telemetry, and rejection controls passed"
}
check_tools() {
    bin=$1
    "$bin/schedule_check"
    "$bin/slack_check"
    "$bin/terminal" verify
    "$bin/terminal" floor >"$d/floor"
    cmp floor.ndjson "$d/floor"
    "$bin/terminal" bands 13 | jq -e '.gate_floor==32 and .large_last_level==5569' >/dev/null
    reject "$bin/terminal" joint 8
    reject "$bin/terminal" bands -1
    "$bin/terminal" check
    "$bin/terminal" products check
    "$bin/terminal" emit 16 >"$d/fixed"
    "$bin/terminal" quick emit >"$d/quick"
    reject "$bin/terminal" emit -1
    reject "$bin/terminal" emit 65537
    reject "$bin/terminal" emit 1x
    check_run "$bin/fg-run"
    if [ "${DEEP:-0}" = 1 ]; then
        "$bin/terminal" beam check
        "$bin/terminal" split emit >"$d/split"
        "$bin/terminal" defer emit >"$d/regenerated"
        cmp word.fg "$d/regenerated"
        "$bin/terminal" sparse emit >"$d/sparse"
        if [ "$bin" = . ]; then
            "$bin/terminal" joint 6 emit >"$d/joint"
            cmp joint.fg "$d/joint"
        else
            "$bin/terminal" joint 4 emit >"$d/san-joint"
        fi
        echo "Independent search regenerated word.fg byte for byte"
    fi
}
check_tools .
sanitize schedule.c schedule_check.c -o "$d/schedule_check"
sanitize slack_check.c -o "$d/slack_check"
sanitize run.c batch.c -o "$d/fg-run"
# OPENMP is a compiler flag list or empty when requesting a serial build.
sanitize ${OPENMP--fopenmp} terminal.c schedule.c ../reuse/gates.c -lgmp -o "$d/terminal"
check_tools "$d"
