#!/bin/sh
set -eu
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
fail() {
    if "$@" >"$w/stdout" 2>"$w/stderr"; then echo "unexpected success $*" >&2; exit 1; fi
    if grep -Ei 'Sanitizer|runtime error' "$w/stderr"; then exit 1; fi
}
(cd sample && sha256sum -c SHA256SUMS)
set -- sample/zeta.json sample/dirichlet5.json
bin=./forge-lf
a="$w/a"
$bin pack "$a" "$@"
$bin pack "$w/b" "$@"
cmp "$a" "$w/b"
fail $bin pack "$a" sample/zeta.json
cmp "$a" "$w/b"
fail $bin pack "$w/dup" "$@" sample/zeta.json
test ! -e "$w/dup"
$bin verify "$a" "$@" | jq -e --arg hash "$(sha256sum < "$a" | cut -d' ' -f1)" \
    '.verified_pages == 2 and .verified_image == $hash' >/dev/null
fail $bin verify "$a" sample/dirichlet5.json sample/zeta.json
fail $bin verify "$a" sample/zeta.json
$bin summary "$a" | jq -e '.rows==3 and .pages==2 and .positive_zeros==289 and .coefficient_slots==300
   and .within_row_gaps==286 and .rational==1 and .integral_slots==220' >/dev/null
$bin show "$a" 1-1-1.1-r0-0-0 | jq -e '.zero_count==30 and .integer_coefficients[99]=="1"
   and (.positive_zeros_binary64[0]-14.134725141734695|fabs)<1e-13' >/dev/null
$bin show "$a" 1-5-5.2-r1-0-0 | jq -e '.zero_count==130 and .integer_coefficients[:5]==["1",null,null,"-1","0"]
   and (.z1-6.183578195450854|fabs)<1e-14' >/dev/null
fail $bin show "$a" 1-missing
$bin count "$a" 0 10 23 | jq -e '.count==2 and .repeats==23' >/dev/null
./example "$a" | grep -q 'below 10: 2'
$bin rows "$a" > "$w/rows"
$bin probe "$a" 2 3 3 > "$w/probe"
sh kb/import.sh --probe "$w/probe" "$w/rows" > "$w/overlay"
jq -e '.snapshot.row_count==3 and .experiment.result.used==1 and .experiment.result.nonrational==2
    and .records["LMFDB.lfunc_lfunctions:1-5-5.3-r1-0-0"].page_row==1' "$w/overlay" >/dev/null
head -c 50 "$a" > "$w/short"
fail $bin verify "$w/short"
cp "$a" "$w/corrupt"
chmod u+w "$w/corrupt"
printf X | dd of="$w/corrupt" bs=1 seek=111 conv=notrunc status=none
fail $bin verify "$w/corrupt"
jq -n '{table:"lfunc_lfunctions",data:[
   {degree:1,label:"1-example",conductor:"1234567890123456789012345",z1:{data:"1.25",prec:12},
    dirichlet_coefficients:[1,"-15000000000000001",1.5,null,"9007199254740993","I",0]},
   {degree:1,label:"1-missing",conductor:11},
   {degree:1,label:"1-repeated",conductor:17,positive_zeros:["2","2"]}]}' > "$w/control"
$bin pack "$w/c" "$w/control"
$bin show "$w/c" 1-example | jq -e '.z1==1.25 and .conductor=="1234567890123456789012345"
 and .integer_coefficients==["1","-15000000000000001",null,null,"9007199254740993",null,"0"]' >/dev/null
$bin count "$w/c" 1.25 2 | jq -e '.count==1' >/dev/null
$bin summary "$w/c" | jq -e '.with_z1==2 and .within_row_gaps==1 and .mean_raw_gap==0' >/dev/null
for expr in '.degree=0' '.label="2-xx"' '.conductor=-1' '.rational="true"' \
    '.positive_zeros=[3,2]' '.z1="nan"' '.z1=0' '.dirichlet_coefficients=[0,1]'; do
    jq ".data[0] |= ($expr)" "$w/control" > "$w/bad"
    fail $bin pack "$w/not-made" "$w/bad"
    test ! -e "$w/not-made"
done
printf '<html>challenge</html>' > "$w/bad"
fail $bin pack "$w/not-made" "$w/bad"
echo "mapped image, provenance, precision and replay tests passed"
