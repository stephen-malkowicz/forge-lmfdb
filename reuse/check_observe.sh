#!/bin/sh
set -eu
cd "$(dirname "$0")"
src=$PWD
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cd "$d"
export ASAN_OPTIONS=detect_leaks=0:exitcode=86 UBSAN_OPTIONS=halt_on_error=1:exitcode=87
cc=${CC:-cc}
"$cc" -O3 -Wall -Wextra -std=c17 -Werror "$src/observe_check.c" -pthread -o worker
for mode in native san; do
    flags='-O3'
    if [ "$mode" = san ]; then flags='-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie'; fi
    "$cc" $flags -Wall -Wextra -std=c17 -Werror "$src/observe_check.c" -pthread -o fuzz
    "$cc" $flags -Wall -Wextra -std=c17 -Werror "$src/observe.c" -o observer
    ./fuzz
    ./observer --ms 5 --tasks --pmu "$mode" worker ./worker child do-not-record >output
    test "$(wc -c <output)" -eq 8192
    test "$(stat -c %a "$mode")" = 600
    if grep -E 'do-not-record|secret|test\)' "$mode"; then exit 1; fi
    jq -se '
         .[0].event=="begin" and .[-1].code==0 and .[-1].threads_seen==3 and
         .[-1].wchar==8192 and .[-1].rss_kib>4096 and .[-1].event=="run" and
         (.[-1].pmu.cycles|has("errno") or has("raw")) and
         .[-1].thread_samples==length-2 and
         any(.[]; .event=="sample" and (.tasks|length)==3 and .threads==3 and
             .rss_bytes>4096 and (.tasks | all(.cpu>=0 and .voluntary>=0)))' "$mode" >/dev/null
    jq -se -f "$src/observe.jq" "$mode" >summary
    jq -e '.thread_peak_seen==3 and (.task_cpu|length)>=3 and .wchar==8192' summary >/dev/null
    sed '$d' "$mode" >broken
    if jq -se -f "$src/observe.jq" broken >/dev/null 2>&1; then exit 1; fi
    for i in 1 2 3 4 5; do
        ./observer "$mode-short$i" short sh -c 'printf 12345' >output
        test "$(cat output)" = 12345
        jq -se 'length==2 and .[-1].wchar==5 and .[-1].thread_samples==0 and .[-1].syscw>=1' "$mode-short$i" >/dev/null
    done
    bad() {
        expected=$1
        shift
        code=0
        ./observer "$@" 2>stderr || code=$?
        test "$code" = "$expected"
    }
    bad 125 "$mode" duplicate touch should-not-exist
    test ! -e should-not-exist
    bad 2 --tasks absent invalid true
    bad 2 --ms -1 absent invalid true
    bad 2 --ms 60001 absent invalid true
    bad 2 --ms 18446744073709551616 absent invalid true
    bad 2 absent 'bad"label' true
    test ! -e absent
    bad 127 "$mode-notfound" missing /nonexistent-test-command
    bad 37 "$mode-exit" exit sh -c 'exit 37'
    bad 143 "$mode-signal" signal sh -c 'kill -TERM $$'
    jq -se '.[-1].signal==15' "$mode-signal" >/dev/null
    echo "$mode monitor, threads, privacy, short I/O, exit and signal tests passed"
done
