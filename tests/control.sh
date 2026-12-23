#!/bin/sh
# Separate local control. No LMFDB capture or KB export in this experiment.
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
./control > "$d/quadratic.json"
./forge-lf pack "$d/control" "$d/quadratic.json"
./forge-lf probe "$d/control" 2 3 3 > "$d/m3"
./forge-lf probe "$d/control" 2 3 2 > "$d/m2"
jq -e '.used==99 and .counts==[[0,0,0],[0,22,25],[1,26,25]] and
       .rank_f2==2 and .rank_f3==2 and .collision_pairs==1156 and
       ((.mutual_information_bits-0.010691841038071137)|fabs)<1e-13' "$d/m3" >/dev/null
jq -e '.used==99 and .counts==[[0,0],[1,98]] and .collision_pairs==4753
       and .mutual_information_bits==0 and .rank_f2==1' "$d/m2" >/dev/null
./forge-lf rows "$d/control" > "$d/rows"
if sh kb/import.sh "$d/rows" > /dev/null 2>&1; then
    echo 'local control must not receive LMFDB links' >&2
    exit 1
fi
echo "99 local quadratic character controls passed"
