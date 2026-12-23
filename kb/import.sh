#!/bin/sh
# The base knowledge stores and the exported rows are read-only inputs.
set -eu
probe=
if [ "$#" -gt 0 ] && [ "$1" = --probe ]; then
    if [ "$#" -lt 3 ] || [ -z "$2" ]; then echo 'Expected --probe PROBE.json ROWS.jsonl' >&2; exit 2; fi
    probe=$2
    shift 2
fi
if [ "$#" -lt 1 ] || [ "$#" -gt 3 ]; then
    echo 'Usage: sh kb/import.sh [--probe PROBE.json] ROWS.jsonl [Pincer_Cost_KB.json [DB64_Lanes.csv]]' >&2
    exit 2
fi
base=$(CDPATH= cd -P "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
hash_file() {
    sum=$(sha256sum < "$1") || return 1
    printf '%s\n' "${sum%% *}"
}
pin() {
    cp -- "$2" "$tmp/$1"
    expected=$(jq -er --arg key "$1" '.sources[$key].sha256' "$base/anchors.json")
    if [ "$(hash_file "$tmp/$1")" != "$expected" ]; then
        echo "Stale $1 reference. Review the source and update the anchors before joining." >&2
        exit 1
    fi
}
cp -- "$1" "$tmp/rows"
rows_sha=$(hash_file "$tmp/rows")
: > "$tmp/PC"
: > "$tmp/DB64"
: > "$tmp/probe"
probe_sha=
if [ -n "$probe" ]; then
    cp -- "$probe" "$tmp/probe"
    probe_sha=$(hash_file "$tmp/probe")
fi
if [ "$#" -ge 2 ]; then
    pin PC "$2"
    # Stream the local knowledge store. Only small, referenced fields need to
    # coexist with the records collected below.
    jq -nc --stream 'reduce (inputs | select(length == 2) | .[0] as $p |
      select($p[0]=="namespace" or $p[0]=="schema"
        or ($p[0]=="tasks" and ($p[2]=="id" or $p[2]=="title"))
        or ($p[0]=="index" and ($p[1]=="content_sha256" or $p[1]=="heads"))))
      as $item ({};setpath($item[0];$item[1]))' "$tmp/PC" > "$tmp/projected"
    mv "$tmp/projected" "$tmp/PC"
fi
if [ "$#" -ge 3 ]; then pin DB64 "$3"; fi
jq -RneS --slurpfile refs "$base/anchors.json" --slurpfile pc "$tmp/PC" \
    --slurpfile probe "$tmp/probe" --arg probe_sha "$probe_sha" \
    --rawfile db "$tmp/DB64" --arg digest "$rows_sha" \
    -f "$base/overlay.jq" "$tmp/rows"
