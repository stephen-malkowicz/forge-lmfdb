#!/bin/sh
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
set -- sample/zeta.json sample/dirichlet5.json
./forge-lf pack "$d/base" "$@"
./lf-audit "$d/base" "$@" > "$d/result"
jq -e '.ordinates==289 and .rounding_errors==0 and .collapsed_gaps==0
    and .max_directional_ulp_approx <= 0.5' "$d/result" >/dev/null
cat "$d/result"
# The exact halfway point between 1 and the following binary64 value.
mid=1.00000000000000011102230246251565404236316680908203125
page() {
    printf '{"table":"lfunc_lfunctions","data":[{"label":"1-test","degree":1,"conductor":1,"positive_zeros":[%s]}]}\n' "$1" > "$d/page"
}
page "\"1.0e-100\",0.1234567890123456789123456789,\"$mid\",\"1.5\",\"1.5\",\"1e100\""
./forge-lf pack "$d/tie" "$d/page"
./lf-audit "$d/tie" "$d/page" | jq -e '.ties==1 and .rounding_errors==0 and .equal_decimals==1' >/dev/null
page '"1","1.000000000000000000001"'
./forge-lf pack "$d/close" "$d/page"
if ./lf-audit "$d/close" "$d/page" > "$d/close.json"; then exit 1; fi
jq -e '.collapsed_gaps==1 and .rounding_errors==0' "$d/close.json" >/dev/null
page '"1.000000000000000000001","1"'
./forge-lf pack "$d/reverse" "$d/page"
if ./lf-audit "$d/reverse" "$d/page" > "$d/reverse.json"; then exit 1; fi
jq -e '.descending_decimals==1' "$d/reverse.json" >/dev/null
for x in 184467440737095516150000 '"1e-5000"' '"3.0foo"' '"1e+900"' '"1e-320"' '"inf"'; do
    page "$x"
    if ./forge-lf pack "$d/bad" "$d/page" 2>/dev/null; then exit 1; fi
done
echo 'exact decimal, halfway, adjacent and out-of-range checks passed'
# Repeated and missing entries keep their original positions around binary64
# and signed-integer limits. Out-of-range values never saturate to residues.
printf '%s\n' '{"table":"lfunc_lfunctions","data":[{"degree":1,"label":"1-test","conductor":1,"dirichlet_coefficients":[1,9007199254740993,-9007199254740993,9223372036854775806,-9223372036854775807,9223372036854775807,-9223372036854775808,"9223372036854775808000000000000","-92233720368547758090000000000",1.0,0]}]}' > "$d/int"
./forge-lf pack "$d/ints" "$d/int"
./forge-lf show "$d/ints" 1-test | jq -e '.integer_coefficients ==
   ["1","9007199254740993","-9007199254740993","9223372036854775806","-9223372036854775807",
    null,null,null,null,null,"0"]' >/dev/null
echo 'integer boundary checks passed'
# Strict json-c versions can reject an oversized bare literal at parse time.
# On versions that accept it, it must never turn into an observed residue.
sed 's/"9223372036854775808000000000000"/9223372036854775808000000000000/' "$d/int" > "$d/wide"
rc=0
./forge-lf pack "$d/wide-img" "$d/wide" 2>"$d/err" || rc=$?
if [ "$rc" -eq 0 ]; then
    ./forge-lf show "$d/wide-img" 1-test | jq -e '.integer_coefficients[7]==null' >/dev/null
else
    test "$rc" -eq 1
    grep -q 'invalid JSON page' "$d/err"
    test ! -e "$d/wide-img"
fi
