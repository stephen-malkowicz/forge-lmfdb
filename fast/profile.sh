#!/bin/sh
# Emit only JSONL on success. The benchmark owns a fresh isolated directory.
set -eu
base=$(cd "$(dirname "$0")" && pwd)
baseline=''
if [ "$#" -gt 0 ]; then baseline=$(realpath "$1"); fi
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cd "$d"
"$base/watch" host
run() {
  label=$1
  shift
  if "$base/watch" run "$label" "$@" >result 2>log; then
     jq -ce . log
  else
     cat log >&2
     exit 1
  fi
}
run generate "$base/scale"
set -- page-*.json
run setup "$base/forge.fast" pack base.lfm "$@"
"$base/scale" base.lfm >/dev/null
printf '{"event":"sample","pages":%d,"bytes":%d,"sha256":"%s"}\n' "$#" "$(wc -c <base.lfm)" "$(sha256sum base.lfm|cut -d' ' -f1)"
i=1
while [ "$i" -le "${TRIALS:-15}" ]; do
  printf '{"event":"trial","i":%d}\n' "$i"
  case $((i%3)) in
    0) order='original fast stream';;
    1) order='fast stream original';;
    2) order='stream original fast';;
  esac
  for x in $order trace; do
    if [ "$x" = original ]; then
      [ -n "$baseline" ] || continue
      prog=$baseline
    else
      prog="$base/forge.$x"
    fi
    run "pack.$x" "$prog" pack new.lfm "$@"
    cmp new.lfm base.lfm
    rm new.lfm
  done
  run verify "$base/forge.trace" verify base.lfm "$@"
  run count "$base/forge.trace" count base.lfm 3 8 2000
  jq -ce 'select(.count==5000 and .rows==10000)' result
  i=$((i+1))
done
run audit "$base/audit" base.lfm "$@"
jq -ce 'select(.ordinates==9000 and .rounding_errors==0)' result
run export "$base/forge.trace" rows base.lfm
test "$(wc -l <result)" -eq 10000
run controls "$base/forge.trace" pack control.lfm "$base"/../sample/zeta.json "$base"/../sample/dirichlet5.json
run probe "$base/forge.trace" probe control.lfm 2 3 3
jq -ce . result
run precision "$base/audit" control.lfm "$base"/../sample/zeta.json "$base"/../sample/dirichlet5.json
jq -ce 'select(.rounding_errors==0)' result
