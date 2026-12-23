# Link an L-function sample to Pincer

This adapter creates a separate JSON index for a Forge export. It reads the knowledge stores only when you supply their paths. Keep them outside the repository and redirect output to a fresh file. Run the examples from the project root with a POSIX shell, jq 1.6+ and GNU coreutils.

Given one JSONL export and, optionally, a probe result from that same image, run

```sh
sh kb/import.sh work/rows.jsonl > work/overlay.json
jq '.records[] | select(.rational and .coeff_count > 0) | .label' work/overlay.json

sh kb/import.sh --probe work/probe.json work/rows.jsonl > work/run.json
jq '.experiment.result | {p,q,used,rank_f2,rank_f3,mutual_information_bits}' work/run.json
```

For a verified join, set `PC` to the path of `Pincer_Cost_KB.json` and `DB64` to the path of `DB64_Lanes.csv`. The last path is optional. The same `--probe` flag works here.

```sh
sh kb/import.sh work/rows.jsonl "$PC" "$DB64" > work/joined.json
jq '{audit: .anchors["PC.A2"], snapshots: .index.backlinks["PC.A2"]}' work/joined.json
sh kb/test.sh "$PC" "$DB64"
```

Absent sources have `verified: false`. The join checks file hashes, the Pincer namespace, schema and index digest, and the referenced IDs at specific JSON pointers and CSV lines. It includes task titles and head hashes. Changed bytes, including line endings, stop the join. Review the updated sources and revise `anchors.json` before using a new version.

## Reading the index

- Record keys use the LMFDB table and label, e.g. `LMFDB.lfunc_lfunctions:1-1-1.1-r0-0-0`. The live URL provides context. Use the archived page hash and zero-based row for original values. The conductor and nullable Lhash stay as strings. The first positive ordinate is a binary64 approximation.
- The snapshot ID hashes the exact JSONL bytes. Reordering lines changes the snapshot ID but preserves record keys. Export line numbers start at one. Use the engine to verify the original image and pages. The adapter checks the consistency of the exported references.
- The optional experiment ID hashes the exact probe JSON bytes. The join checks the image hash, sample size, rationality totals, exclusions and matrix counts. It recomputes support size, collision pairs, collision probability, entropies and mutual information from those counts, using an absolute tolerance of `1e-10` for real values. Replay the C probe to check ranks and confirm the matrix against the coefficients.
- Backlinks point to the whole sample. PC.K1 checks provenance, PC.E1 the empirical law, and PC.A2 the matrix and field. DB64.B2 and DB64.D1 flag limits on interpreting support rank and prime dependence. These are navigation links only. They never update Pincer tasks, acceptance, proof dependencies or the DB64 plan.

The adapter streams the Pincer file and holds one projected record index in memory. Export one bounded sample at a time. Empty exports, duplicate labels, repeated page rows, synthetic `1-control-` labels and mixed images fail. Run `sh kb/test.sh` for standalone checks. After building Forge, run `sh tests/fuzz_kb.sh` to exercise 216 generated records, four probe configurations, reversed rows and invalid mutations.
