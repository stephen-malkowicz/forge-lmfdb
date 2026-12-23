#!/bin/sh
# Synthetic observations deliberately exercise missing data and unequal field ranks.
set -eu
bin=${1:-./forge-lf}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
image="$work/probe.lf"
jq -n '
  [[1,0,1], [1,0,2], [1,1,0], [1,1,2], [1,-1,0], [1,2,-2], [1,0,1],
   [1,null,4], [1,2], [1], [1,4,2], [1,4,2]] | to_entries |
  {table:"lfunc_lfunctions",data:map({
     label:("2-test-" + (.key|tostring)), degree:2, conductor:11,
     rational:(if .key == 11 then null else .key != 10 end),
     motivic_weight:(if .key == 6 then null elif .key == 5 then 1 else 0 end),
     dirichlet_coefficients:.value
  })}' > "$work/page.json"
"$bin" pack "$image" "$work/page.json" >/dev/null
"$bin" probe "$image" 2 3 3 > "$work/probe.json"
jq -e '
  (.image_sha256 | test("^[0-9a-f]{64}$")) and
  .rows == 12 and .used == 7 and .nonrational == 1 and .rational_unknown == 1 and
  .missing_p_only == 1 and .missing_q_only == 1 and .missing_both == 1 and
  .weight_min == 0 and .weight_max == 1 and .mixed_weights and .weight_missing == 1 and
  .counts == [[0,2,1],[1,0,1],[1,1,0]] and .support_cells == 6 and
  .rank_f2 == 2 and .rank_f3 == 3 and .collision_pairs == 1 and
  ((.collision_probability - 1/21) | fabs < 1e-13) and
  ((.entropy_joint_bits - 2.5216406363433184) | fabs < 1e-13) and
  ((.mutual_information_bits - 0.5916727785823274) | fabs < 1e-13)
' "$work/probe.json" >/dev/null
"$bin" probe "$image" 3 2 3 | jq -e --slurpfile a "$work/probe.json" '
  .counts == ($a[0].counts|transpose) and .image_sha256 == $a[0].image_sha256' >/dev/null
"$bin" probe "$image" 2 3 64 | jq -e '.counts[63][0] == 1 and .counts[2][62] == 1' >/dev/null
"$bin" probe "$image" 5 7 | jq -e '
  .modulus == 2 and .used == 0 and .missing_both == 10 and
  .entropy_joint_bits == null and .mutual_information_bits == null and
  .collision_probability == null and .rank_f2 == 0 and .rank_f3 == 0' >/dev/null
for args in "2 2" "3 4" "-7 2" "2 3 1" "2 3 65" "2 4294967298"; do
    # Parameters are literal numeric strings split into two or three arguments.
    if "$bin" probe "$image" $args >/dev/null 2>&1; then
        echo "unexpected success with $args" >&2
        exit 1
    fi
done
echo "probe tests passed"
