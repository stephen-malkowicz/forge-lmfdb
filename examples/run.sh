#!/bin/sh
# Run from the project root. Combine a snapshot, its hashes and one probe.
set -eu
umask 077
export LC_ALL=C
mkdir -p work
out=$(mktemp -d work/run.XXXXXXXX)
if [ "$#" -eq 0 ]; then
    (cd sample && sha256sum -c SHA256SUMS >&2)
    set -- sample/zeta.json sample/dirichlet5.json
elif [ "$#" -eq 1 ] && [ -d "$1" ]; then
    dir=$1
    set -- "$dir"/page-*.json
    jq -er '
      if .schema != "forge.lmfdb.fetch/v1" or (.pages|length)==0
         or any(.pages[]; (.file|test("^page-[0-9]{4}\\.json\\z")|not)
            or (.sha256|test("^[a-f0-9]{64}\\z")|not))
      then error("invalid snapshot manifest")
      else .pages[] | "\(.sha256)  \(.file)" end' "$dir/manifest.json" > "$out/expected"
    (cd "$dir" && sha256sum page-*.json) > "$out/actual"
    cmp "$out/expected" "$out/actual"
    jq -r '.stop' "$dir/manifest.json" >&2
fi
./forge-lf pack "$out/data.lfm" "$@"
./forge-lf verify "$out/data.lfm" "$@" > "$out/verified.json"
./lf-audit "$out/data.lfm" "$@" > "$out/precision.json"
./forge-lf rows "$out/data.lfm" > "$out/rows.jsonl"
./forge-lf summary "$out/data.lfm" > "$out/summary.json"
./forge-lf probe "$out/data.lfm" "${P:-2}" "${Q:-3}" "${MOD:-3}" > "$out/probe.json"
set -- --probe "$out/probe.json" "$out/rows.jsonl"
if [ -n "${PC:-}" ]; then set -- "$@" "$PC"; fi
if [ -n "${DB64:-}" ]; then
    : "${PC:?DB64 requires PC}"
    set -- "$@" "$DB64"
fi
sh kb/import.sh "$@" > "$out/overlay.json"
(cd "$out" && sha256sum data.lfm verified.json precision.json rows.jsonl summary.json probe.json overlay.json > SHA256SUMS)
printf '%s\n' "$out"
