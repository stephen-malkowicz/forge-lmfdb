#!/bin/sh
# Deterministic property checks through the real pack, rows and probe commands.
set -eu
export LC_ALL=C
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
trap 'exit 1' HUP INT TERM
hash() { sha256sum < "$1" | cut -d ' ' -f 1; }
reject() {
    if sh kb/import.sh "$@" > "$w/out" 2>"$w/log" || [ -s "$w/out" ]; then
        echo "KB accepted mutation $edit" >&2
        exit 1
    fi
}
# Park-Miller products stay below 2^53. Preserve large integer text and stress
# tiny, very large and repeated zeros plus negative and missing coefficients.
for seed in 37 199 2026; do
    jq -nc --argjson seed "$seed" '
      {table:"lfunc_lfunctions", data:[
        foreach range(72) as $i ($seed; (. * 48271) % 2147483647;
          . as $v | (1 + $v%4) as $d |
          {degree:$d,label:"\($d)-fixture-\($seed)-\($i)",
           Lhash:"9007199254740993\($v)", conductor:"18446744073709551616\($v)",
           rational:[true,true,false,null][$v%4],motivic_weight:($v%3),
           order_of_vanishing:($v%2),positive_zeros:[null,["1e-250","1e-250"],
             ["1e300"],["14.13472514173469379045725198"]][$v%4],
           dirichlet_coefficients:[1,[$v,-$v,null,"9007199254740993"][$v%4],
             [-2,0,"-9223372036854775807",null,$v][$v%5]]})]}' > "$w/$seed.page"
done
./forge-lf pack "$w/img" "$w"/*.page
./forge-lf rows "$w/img" > "$w/rows"
for args in "101 103 7" "2 3 2" "3 2 64" "2 3 5"; do
    ./forge-lf probe "$w/img" $args > "$w/probe"
    sh kb/import.sh --probe "$w/probe" "$w/rows" > "$w/index"
    jq -e --slurpfile rows "$w/rows" --slurpfile run "$w/probe" \
        --arg image "$(hash "$w/img")" --arg digest "$(hash "$w/probe")" '
        .records as $r | .snapshot.image_sha256==$image
        and .experiment.id==("sha256:"+$digest)
        and .experiment.result==($run[0] | del(.image_sha256))
        and ($r|length)==216 and all($rows|to_entries[];
          .value as $v | $r["LMFDB.lfunc_lfunctions:"+$v.label] as $o |
          $o.export_line==.key+1 and $o.z1_binary64==$v.z1
          and $o.conductor==$v.conductor and $o.Lhash==$v.Lhash
          and $o.rational==$v.rational and $o.page_sha256==$v.page_sha256
          and $o.page_row==$v.page_row)' "$w/index" >/dev/null
done
tac "$w/rows" > "$w/reverse"
sh kb/import.sh "$w/reverse" > "$w/reordered"
jq -e --slurpfile a "$w/index" '.snapshot.id != $a[0].snapshot.id
   and (.records|map_values(del(.export_line)))==($a[0].records|map_values(del(.export_line)))' \
   "$w/reordered" >/dev/null

# Mutate a different input line each time. A failure must leave stdout empty.
line=37
for edit in '.label="1-control-0"|.degree=1' '.z1=-1' '.z1="1e300"' '.z1=0' \
    '.z1="OVERFLOW"|.zero_count=1' '.z1=1e-999|.zero_count=1' '.page_row=100' \
    '.order_of_vanishing=-1' '.degree=1.25' '.motivic_weight=2147483648' \
    '.coeff_count=9007199254740992' '.conductor="0123"' '.Lhash=9007199254740993'; do
    line=$((line * 48271 % 216 + 1))
    jq -c "if input_line_number==$line then $edit else . end" "$w/rows" > "$w/edited"
    sed 's/"OVERFLOW"/1e999/g' "$w/edited" > "$w/bad"
    reject "$w/bad"
done
for edit in '.rank_f2=0' '.counts[0][0]=-1' '.modulus=5.5' '.p=4294967296' \
    '.collision_probability=null' '.collision_pairs+=1' '.support_cells+=1' \
    '.entropy_joint_bits+=0.01' '.mutual_information_bits="0"' '.entropy_p_bits=1e999'; do
    jq -c "$edit" "$w/probe" > "$w/bad"
    reject --probe "$w/bad" "$w/rows"
done
echo 'KB properties passed (216 generated records, 4 probes, reverse order and 23 mutations)'
