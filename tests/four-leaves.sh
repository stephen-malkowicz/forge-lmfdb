#!/usr/bin/env bash
# Isolate edits, byte comparisons and failed rebuilds from the user's work.
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
copy="$tmp/checkout with spaces"
mkdir -p "$copy/tools" "$copy/formal/FourLeaves"
cp "$root"/formal/FourLeaves/*.agda "$copy/formal/FourLeaves/"
cp "$root/tools/four-leaves" "$copy/tools/"
tool() { bash "$copy/tools/four-leaves" "$@"; }
reject() {
    if tool "$@" >"$tmp/out" 2>"$tmp/err"; then
        printf 'Unexpected success for %s\n' "$*" >&2
        exit 1
    fi
}

reject verify
reject day 36
db=$(tool build)
tool verify
cp "$db" "$tmp/good.db"
tool day 36 | jq -e 'length == 1 and .[0].agda_term == "Knowledge.lesson k36" and .[0].anchor == "Coverage.Rate.bound"' >/dev/null
tool day 47 | jq -e '.[0].slot == 4 and .[0].residue == 2' >/dev/null
tool day 52 | jq -e '. == []' >/dev/null
tool stage 0 | jq -e '.[0].level == 0' >/dev/null
tool stage 4 | jq -e '.[0].theorem == "Practice.L4.every-routing-fails"' >/dev/null
tool deps 47 | jq -e 'map(.day)==[2,4,6,9,11,14,18,22,25,27,31,36,40,42,44]' >/dev/null
tool deps 2 | jq -e '. == []' >/dev/null
tool square | jq -e 'map([.a,.b,.c,.d])==[[2,4,1,4],[1,4,3,2],[0,2,1,1],[0,2,4,2]]' >/dev/null
for bad in '1 OR 1=1' '1; DROP TABLE lesson' -1 '00' 3000000000 'a' ''; do
    reject day "$bad"
done
reject stage 7
reject gap 4
tool gap 2 | jq -e '.[0] == {"gates":2,"maximum":4,"first_missing":5}' >/dev/null
reject day
reject build extra
reject invalid
tool verify

# Stale source and a failed type check must not clobber the last good DB.
gloss="$copy/formal/FourLeaves/Rosetta.agda"
sed -i 's/card 47 "Visitors"/card 48 "Visitors"/' "$gloss"
reject day 36
reject build
grep -Fq 'register ≡ dates' "$tmp/err"
cmp "$tmp/good.db" "$db"
cp "$root/formal/FourLeaves/Rosetta.agda" "$gloss"
tool verify
# Corrupt output and a legitimate SQLite edit must both fail the receipt.
printf 'broken' >"$db"
reject verify
cp "$tmp/good.db" "$db"
sqlite3 -init /dev/null -bail "$db" "UPDATE lesson SET scope='changed' WHERE day=36;"
reject day 36
cp "$tmp/good.db" "$db"
tool verify
echo 'Four Leaves checks passed, including stale source and failed rebuild'
