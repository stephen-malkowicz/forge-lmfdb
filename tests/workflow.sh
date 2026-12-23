#!/bin/sh
set -eu
root=$(pwd)
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
unset P Q MOD PC DB64
cd "$dir"
for path in forge-lf lf-audit kb sample; do ln -s "$root/$path" "$path"; done
run=$(sh "$root/examples/run.sh")
(cd "$run" && sha256sum -c SHA256SUMS >/dev/null)
jq -e --slurpfile verified sample/verified-overlay.json '
  .records==$verified[0].records and .experiment.result==$verified[0].experiment.result
  and .snapshot.image_sha256==$verified[0].snapshot.image_sha256
  and .sources.PC.verified==false and .sources.DB64.verified==false' "$run/overlay.json" >/dev/null
mkdir capture
cp sample/dirichlet5.json capture/page-0000.json
hash=$(sha256sum < capture/page-0000.json | cut -d ' ' -f1)
jq -n --arg hash "$hash" '{schema:"forge.lmfdb.fetch/v1",stop:"short_page",
  pages:[{file:"page-0000.json",sha256:$hash}]}' > capture/manifest.json
run=$(sh "$root/examples/run.sh" capture)
jq -e '.experiment.result.used==0 and .experiment.result.mutual_information_bits==null' "$run/overlay.json" >/dev/null
printf '\n' >> capture/page-0000.json
if sh "$root/examples/run.sh" capture >/dev/null 2>&1; then exit 1; fi
echo "offline workflow, zero eligible rows and altered manifest source checks passed"
