#!/bin/sh
set -eu
lfetch=${1:-./lfetch}
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
trap 'exit 1' INT HUP TERM

# Keep the tests offline, including accidental network calls from regressed code.
export HTTPS_PROXY=http://127.0.0.1:1 https_proxy=http://127.0.0.1:1 no_proxy= NO_PROXY=
"$lfetch" --help >/dev/null
fail() {
    expected=$1
    shift
    rc=0
    "$lfetch" "$@" >/dev/null 2>&1 || rc=$?
    if [ "$rc" != "$expected" ]; then
        echo "lfetch $*: expected status $expected, got $rc" >&2
        exit 1
    fi
}
fail 2 "$d/raw" --pages 3
fail 2 "$d/raw" --degree 2 --pages 101
fail 2 "$d/raw" --degree 2 --degree 2
fail 2 "$d/raw" --conductor 0
fail 2 "$d/raw" --label 'x&_offset=8'
fail 2 "$d/raw" --primitive 1 --rational 1
fail 2 "$d/raw" --degree 1 --rational true
fail 2 "$d/raw" --degree 9223372036854775808
fail 2 "$d/raw" --label ''
fail 1 "$d" --conductor 5
fail 1 "$d/raw" --degree 1 --conductor 5 --rational 0 --primitive 1 --pages 2
test -z "$(ls -A "$d")"
echo 'lfetch option, no-clobber and offline failure tests passed'
