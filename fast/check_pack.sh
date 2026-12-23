#!/bin/sh
# All paths are freshly allocated. No edits to the source collection.
set -eu
cd "$(dirname "$0")"
r=$PWD
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
export ASAN_OPTIONS=detect_leaks=0:exitcode=86 UBSAN_OPTIONS=halt_on_error=1:exitcode=87
# Force exactly one cached page in the 100x100 control.
${CC:-cc} ${CPPFLAGS:-} -std=c17 -fopenmp-simd -DLF_PREFIX=940 -no-pie -O1 \
  -g -fsanitize=address,undefined -fno-omit-frame-pointer -DLF_METER \
  ../src/main.c ../src/map.c ../src/pack.c ../src/probe.c ../src/scan.c fault.c \
  -Wl,--wrap=fsync,--wrap=read -o "$d/partial" ${JSON_LIBS:--ljson-c} -lcrypto -lm
cd "$d"
"$r/scale"
set -- page-*.json
"$r/forge.stream" pack stream "$@"
"$r/forge.fast" pack prefix "$@"
./partial pack mixed "$@" 2>log
cmp prefix mixed
cmp prefix stream
jq -se 'any(.[]; .phase=="page.cook_prefix" and .calls==1) and
        any(.[]; .phase=="page.fill" and .calls==99)' log >/dev/null
"$r/scale" prefix
for f in change file dir; do
    status=0
    LF_FAIL=$f ./partial pack "$f" page-0000.json 2>err || status=$?
    test "$status" -eq 1 || { cat err >&2; exit 1; }
    if [ "$f" = dir ]; then
        "$r/forge.fast" verify dir page-0000.json
    else
        test ! -e "$f"
    fi
    if [ "$f" = change ]; then grep -q "changed between passes" err; fi
done
test -z "$(find . -name '*.tmp.*' -print)"
if "$r/forge.fast" pack prefix page-0000.json 2>/dev/null; then exit 1; fi
cmp prefix mixed
"$r/watch" host | jq -e '.allowed>=1 and .event=="host"' >/dev/null
status=0
"$r/watch" run child sh -c 'exit 37' 2>log || status=$?
test "$status" = 37
jq -e '.event=="run" and .code==37' log >/dev/null
status=0
"$r/watch" run signal sh -c 'kill -TERM $$' 2>log || status=$?
test "$status" = 143
jq -e '.signal==15' log >/dev/null
echo "prefix, stream, mixed, change detection, publication and telemetry checks passed"
