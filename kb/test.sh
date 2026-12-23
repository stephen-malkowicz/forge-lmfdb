#!/bin/sh
set -eu
base=$(CDPATH= cd -P "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
run() { sh "$base/import.sh" "$@"; }
reject() {
    if run "$@" > "$tmp/bad-output" 2>/dev/null || [ -s "$tmp/bad-output" ]; then
        echo "Invalid overlay accepted for $*" >&2
        exit 1
    fi
}
# Synthetic values exercise precision, nulls, object keys and source references.
jq -nc '{label:"1-test",degree:1,conductor:"9007199254740993",
    Lhash:"17917892809981029483707922301037",page_row:0,page_sha256:("a"*64),
    image_sha256:("b"*64),zero_count:1,z1:1.25,coeff_count:3,rational:true}
    | ., (.label="2-test" | .degree=2 | .page_row=1 | .Lhash=null | .z1=null | .zero_count=0)' > "$tmp/rows"
run "$tmp/rows" > "$tmp/overlay"
run "$tmp/rows" > "$tmp/again"
cmp "$tmp/overlay" "$tmp/again"
jq -e --arg hash "$(sha256sum < "$tmp/rows" | cut -d ' ' -f 1)" '
  .snapshot.id == ("sha256:" + $hash) and .snapshot.row_count == 2
  and .records["LMFDB.lfunc_lfunctions:1-test"].conductor == "9007199254740993"
  and .records["LMFDB.lfunc_lfunctions:2-test"].export_line == 2
  and .records["LMFDB.lfunc_lfunctions:2-test"].z1_binary64 == null
  and .index.backlinks["PC.E1"] == [.snapshot.id]
  and (.sources.PC.verified or .sources.DB64.verified | not)
  and .scope == "navigation-only" and (has("tasks") | not)
' "$tmp/overlay" >/dev/null
reject /dev/null
reject "$tmp/rows" "$tmp/rows"
jq -nc '{image_sha256:("b"*64),rows:2,used:2,p:2,q:3,modulus:2,counts:[[1,0],[0,1]],
    nonrational:0,rational_unknown:0,missing_both:0,missing_p_only:0,missing_q_only:0,
    rank_f2:2,rank_f3:2,support_cells:2,collision_pairs:0,collision_probability:0,
    entropy_p_bits:1,entropy_q_bits:1,entropy_joint_bits:1,mutual_information_bits:1}' > "$tmp/probe"
run --probe "$tmp/probe" "$tmp/rows" > "$tmp/pair"
jq -e '.experiment.snapshot == .snapshot.id and
    .experiment.result.mutual_information_bits == 1' "$tmp/pair" >/dev/null
for edit in '.rows=1' '.used=0' '.p=3' '.counts[1][1]=0' '.image_sha256=("a"*64)' \
            '.used=1 | .nonrational=1 | .counts[1][1]=0'; do
    jq -c "$edit" "$tmp/probe" > "$tmp/bad"
    reject --probe "$tmp/bad" "$tmp/rows"
done
for edit in '.label="1-test"' '.page_row=0' '.page_sha256="short"' \
            'if .degree==2 then .image_sha256=("c"*64) else . end' '.conductor=1'; do
    jq -c "$edit" "$tmp/rows" > "$tmp/bad"
    reject "$tmp/bad"
done
if [ "$#" -gt 0 ]; then
    run "$tmp/rows" "$@" > "$tmp/joined"
    jq -e '.sources.PC.verified and .anchors["PC.A2"].title == "Audit rank conversions"
        and (.anchors["PC.E1"].head | length == 64)' "$tmp/joined" >/dev/null
    if [ "$#" -eq 2 ]; then
        jq -e '.sources.DB64.verified' "$tmp/joined" >/dev/null
        reject "$tmp/rows" "$1" "$tmp/rows"
    fi
fi
echo "KB overlay checks passed"
