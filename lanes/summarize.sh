#!/bin/sh
# Aggregate only rows for the same family, width and budget.
set -eu
bin=$1
dir=$2
table=$3
echo family,B,N,h,ordered_pairs,new_pairs,term_lo,term_hi,margin_lo,margin_hi
awk -F, '$4==8 {print $1,$2,$3}' "$table" > "$dir/jobs"
while read -r family B N; do
  f="$dir/$family$B.txt"
  "$bin" "$B" "$N" "$f" >"$dir/priced" 2>"$dir/selected"
  awk -F, -v family="$family" -v b="$B" -v n="$N" '
    NR==FNR {if($1==family && $2==b){if($3!=n)exit 3;expect[$4]=$5} next}
    FNR>1 {if ($2!=expect[$1] || $2-old!=$3) exit 4; old=$2;
        print family "," b "," n "," $0}
    END{if(old!=expect[8])exit 5}' "$table" "$dir/priced"
done < "$dir/jobs"
