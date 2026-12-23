# PRD 3 · LMFDB capture, identity and query paths

**Owner role** · Data engineering  
**Priority** · P0 provenance, P1 new tables, P2 additional indexes  
**User need** · Starting with a label or pinned cohort, reproduce the exact arithmetic inputs used in a result, find their sources, compare snapshots and answer repeated queries without downloading the same bytes.

## Source contracts

| Source | First projection | Identity, caveat and use |
|---|---|---|
| [lfunc_lfunctions](https://www.lmfdb.org/L/data/1-5-5.2-r1-0-0) | Keep [the current projection](../src/fetch.c). Add bad_lfactors, coefficient_field, coeff_info and precision where present | One observation per table, label and snapshot. Keep Lhash, conductor and original origin. Expose missingness explicitly |
| [lfunc_instances](https://www.lmfdb.org/L/data/2-11-1.1-c1-0-0) | label, type, url, Lhash, factors, Lhash_array | Many origin edges per label. Preserve the exact URL and relation type, with unresolved joins visible |
| [mf_newforms](https://www.lmfdb.org/ModularForm/GL2/Q/holomorphic/data/23.2.a.a) | label, level, weight, character, orbit code, traces, field polynomial, discriminant, order index and available proof flags | Orbit sums have different semantics from coefficients of a product L-function. Use a typed link |
| [mf_hecke_nf](https://www.lmfdb.org/ModularForm/GL2/Q/holomorphic/data/54.5.b.a) | label, hecke_orbit_code, an, ap, field_poly, hecke_ring_rank, power basis flag, numerator and denominator matrices in both directions, character values | Align by label and verify orbit identity and basis against the table. Respect order index, value shape and coefficient range |
| Later extensions | Sato–Tate, Artin, local fields, Iwasawa data, gamma factors, special values and zero lists | Require one named experiment, availability census, independent oracle and explicit precision/normalization policy before adding a table |

A table page establishes a candidate field contract. Verify the API projection and representation on a narrow real response before implementing a generic decoder. [Completeness guidance](https://www.lmfdb.org/L/Completeness) warns that dynamic pages can lack data or reliable displayed precision. An unavailable field must never silently become zero.

## Acquisition and restart sequence

1. **Declare** the question, sampling unit, filters, allowed tables, sort key, requested fields, row/byte budgets and inclusion rules. Set the acquisition mode to live, archived raw, curated extraction or generated. Never send private research IDs as public query parameters.
2. **Acquire** in an environment allowed to reach the fixed HTTPS origin. Keep the [existing one-page default](../docs/fetch.md), two-second inter-page pause, 32 MiB decoded page and 256 MiB request caps. The [public API](https://www.lmfdb.org/api/) limits pages to 100 results and roughly 10,000 per query. Refine a real research question or arrange bulk access with the project. Do not attempt a mirror. Reject redirects, challenges, invalid encodings and unexpected status. No automatic retries for a denial.
3. **Archive** exact decoded bytes before transforming numbers. Record request and response metadata, ordered page hash list, elapsed time, status, cursor start, byte count, observed rows, optional source revision and capture tool version. Reconstruct next requests from trusted fields. Never follow arbitrary response URLs. Cross-page reads are not transactional. A restart creates a new capture ID and compares overlap. Never splice changed pages silently.
4. **Revalidate offline** against a strict versioned manifest. Require permitted paths and regular files, exact file set and byte counts, hashes, unique keys, stable sort, correct table and returned filters, contiguous offsets, row totals and a consistent stop reason. Reject duplicate JSON keys in strict mode. Preserve the terminal empty reply or a separately typed receipt in the new version. V1 saves nonempty pages alone, so a historical empty stop cannot always be independently confirmed. A full last page means possibly truncated. Never turn a short page into a theorem about a family.
5. **Publish** via the [staging protocol](Architecture.md), including a post-rename parent sync. Record failed attempts without a ready marker. A verified legacy page hash supports offline exploration even when query history is incomplete. Keep the distinction visible to downstream users.
6. **Pack** the LF subset unchanged in FLFMAP01. Build optional order-specific coordinate and factor files separately. Verify digests, shapes, denominators, monotone offsets, precision flags and source-row backlinks. Preserve original decimal tokens for GMP checks. Shard by frozen identities before exceeding the 1 GiB LF image cap. Avoid building a giant jq object over all shards.
7. **Join and export** a record stream, origin edge stream and a rejected-row ledger. Attach cohort and exclusion counts, unresolved edges, snapshot diffs and versioned [LMFDB credits](https://www.lmfdb.org/citation). Numerical evidence must pass [the replay gate](Evidence.md).

## Index strategy

**Stage 0.** Use the existing contiguous scan for single queries and the existing disposable [z1 range index](../fast/RANGE.md) for repeated intervals. Track repeated identical requests separately. Memoizing an identical interval is a different workload from answering varying intervals.

**Stage 1.** A candidate label index stores a sorted uint32 permutation over existing row numbers plus header, count, ordering version, parent digest and checksum. Compare length-delimited label bytes in a fixed order. Verify a bijection, bounds, strict ordering and the exact parent. Run E04 for hits, misses, hot labels and adversarial prefixes. Include build cost, additional open/page faults and index validation. If it loses, keep linear search. Shard before any 32-bit row overflow.

**Stage 2.** Store adjacency lists as offsets and edge IDs for frequent provenance traversal. Keep numeric database IDs as within-capture cursors only. Large codes travel as decimal strings. A one-to-many join must not multiply empirical mass. Define separate semantic keys for an origin, orbit, embedding, observation and snapshot occurrence. Group validation splits by the connected identity component under declared equivalence edges. Unresolved links need isolation or exclusion from generalization claims.

**Stage 3.** Merge sharded results by exact sufficient statistics. Sum counters for disjoint observations, deduplicate labels across shards, then compute entropy and ranks globally. Never average shard entropies, add support ranks or count each origin as a separate observation. A mutable catalog needs a measured query or concurrency requirement before adoption.

## Acceptance

- E03 rejects the impossible two-row manifest and validates all replayable fields on genuine captures. A page-budget stop remains explicitly incomplete. An unavailable network leaves all archived tests runnable.
- The level-11 fixture has one observation, three origin URLs and two Lhash strings. Keep all three edges. A full alias component belongs to only one train/test side.
- The three-label sample (zeta and both conductor-five characters) has 300 slots, including 80 currently unavailable as integers. The first raw factor convention conflicts with the series. Preserve both source encodings and quarantine that convention. Promote a local factor only after checking its series inverse through the available degree with prime and normalization attached.
- E04 produces a measured use policy or rejects the added index. The scan-only path has no mandatory sidecar read. A stale sidecar is never used.
- The newform dataset supplies raw source and converter digests for E05/E06, or stays explicitly curated. A missing record is an intake finding. It is not a negative arithmetic observation.
