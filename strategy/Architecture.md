# Proposed architecture and decision record

**Decision for discussion** · Keep the C libraries and short-lived command-line tools in one private repository. Stabilize ownership, file formats and reproducibility at the seams. Add one optional arithmetic extension at a time. Preserve the ability to run an experiment on an offline Linux guest from one checked-out revision.

## How a result reaches the knowledge base

```mermaid
flowchart TD
  A["Bounded LMFDB fetch"] --> C["Validate capture and manifest"]
  B["Archived input"] --> C
  C --> D["Immutable source pages"]
  D --> E["Pack LF image"]
  D --> F["Decode exact ring"]
  D --> J["Independent audit"]
  E --> G["Verified read-only view"]
  G --> H["Scan or lazy index"]
  F --> I["Arithmetic experiment"]
  H --> I
  K["Frozen presentation and inputs"] --> L["Replay priced circuit"]
  I --> M["Check result bundle"]
  L --> M
  J --> M
  M --> N["Research index"]
  M --> O["Separate proof review"]
```

An experiment declares which producers and oracles it requires. The diagram shows possible sources. A pure circuit run needs no LMFDB input. A coefficient study needs no circuit to claim a measured statistic. A claimed circuit improvement requires the actual graph and price verifier. A proposed bridge between these routes needs both identities and an explicitly reviewed transport.

## Ownership by boundary

| Boundary | Current starting point | Contract for future changes |
|---|---|---|
| Capture | [fetch.c](../src/fetch.c) | Only component with network access. Table-specific allowlist, strict quotas, immutable bytes, typed stop state |
| Packing and audit | [pack.c](../src/pack.c), [audit.c](../src/audit.c) | Separate processes. Raw numbers survive. Never certify a source value merely because conversion is correct |
| Core view | [lf.h](../src/lf.h), [map.c](../src/map.c), [scan.c](../src/scan.c) | LF owns mapping. Columns are borrowed until close. Format FLFMAP01 stays readable. No live fetch, JSON parse, database access or GMP in the hot scan |
| Derived index | [lf_range.h](../fast/lf_range.h) | Existing sorted z1 snapshot owns its copy. A new row permutation borrows an open LF view and binds the whole image digest. Never persist pointers |
| Arithmetic | [precision](../precision/) | First implement the ranked experiment over test vectors. Extract an exact ring interface once two orders exercise it. Checked fixed-width operations with explicit GMP fallback |
| Graph and replay | [gates.h](../reuse/gates.h), [stage.h](../fast/stage.h), [batch.h](../optimum/batch.h), [wide.h](../optimum/wide.h) | FG01 records the priced program. Compiled plans are disposable. FGBatch and WideScratch each have one owner, never shared concurrently. Share only verified immutable inputs |
| Orchestration | [examples/run.sh](../examples/run.sh), [watch.c](../fast/watch.c) | Shell and jq for bounded control data. C for parsing numeric fields, validation and kernels. No user data sent to a metrics service |
| Research | [KB import](../kb/README.md), [research index](../optimum/research.json) | Append immutable observations and backlinks. Manuscript claims and statuses change only in the separate review process |

## Decisions and rejected alternatives

1. **Preserve the flat image.** Existing scans need a few contiguous arrays. Extra algebraic coordinates in every row would increase IO and bind all readers to unfinished conventions. Put optional vectors, local factors and provenance in separately verified files, with a versioned manifest binding them. A dataset with no LF counterpart gets its own identity. Consider a new main format only after measuring repeated compulsory joins or a real representation limit.
2. **Keep linear scans as the baseline.** A sorted array of row numbers costs four bytes per row before its header. Compare it to a direct scan before considering hashing. Use a range index for interval queries and an inverted mapping for many-to-many origin links. These solve different problems. Start with streamed sorted files plus a bounded jq projection. Reconsider a transactional catalog only when multiple writers or cross-snapshot queries cannot meet a measured target.
3. **Own resources explicitly.** Open once and reuse in one process before adding threads. A worker owns its counters, workspace and output buffer. If replicated tapes dominate measured RSS, split the immutable plan from mutable workspace behind a versioned API with independent lifetime tests. Until then, one prepared batch per worker. Profile first-touch, alignment, output bandwidth and memory traffic along with instruction count.
4. **Keep independent checks executable.** Move common production definitions into headers and linkable C objects. Remove direct inclusion of [rows_check.c](../reuse/rows_check.c) from terminal production code and the prefix CLI implementation from wide_main through small adapters. Preserve at least one separately derived oracle. A shared implementation used twice cannot corroborate itself.
5. **Separate build profiles.** Portable Linux x86-64 baseline for distribution, per-function runtime ISA dispatch, native builds for the execution host, a serial fallback and a distinct AVX-512 ring tool. Do not export a global native compiler flag to portable builds. Quarantine transforms requiring relaxed floating-point semantics.
6. **Choose batch jobs over services.** A single invocation takes a frozen manifest and inputs, then emits a result directory. No daemon, distributed queue, mutable shared memory across sessions, hosted database or Python service is justified yet. Add a service only after reuse benchmarks show process startup dominates a real multi-user workload and there is a specific operational owner.

## Proposed artifact model

| Object | Immutable identity and checks |
|---|---|
| Source page | Digest of exact decoded bytes, table, projection, query, page order, fetch time and offsets. Transport metadata cannot authenticate a mathematical claim |
| Snapshot | Ordered length-delimited page references plus acquisition policy and table schema. A separate raw manifest hash preserves receipt time. Named cohorts describe selected objects and exclusions |
| Image | Whole-file digest plus format and producer version. Verify the embedded digest and offsets before use. Optional side files name the exact parent digest and row order |
| Experiment specification | Frozen dataset references or generator version, domain and omissions, split, parameter list, model and checker, target, permissions, seed, statistical plan and stopping rules |
| Attempt | Spec digest, source revision, build profile, host facts, sample order, allowlisted operation and nonsensitive parameters, timings, resource usage, exit status, separate outputs and diagnostics |
| Result | Component digests plus exact claims, numeric policy, failures, skips, independent checks, evidence level and a reference to the attempt. Verification requires replay |
| Review | Links a specific result to assumptions, reviewer decision and any rejected interpretation. New reviews reference old ones without mutating them |

Use SHA-256 over versioned, deterministic bytes. Specify fixed key order, byte encoding, length delimiters, sorted sets versus ordered lists and explicit absent values. Store large integer identifiers and exact decimals as strings across JSON tools. Retain the exact original JSON bytes. Never derive a digest from host memory addresses, uninitialized padding or ordinary floating-point rendering. Keep a raw-byte ID and a distinct semantic key when duplicates must be tracked across imports.

## Resource and failure model

Preflight each job against declared ceiling and measured headroom. For a replay with output count m and k moduli, budget `4*m*k` bytes for outputs, plus plan construction, final tape, workspace, input mappings, worker stacks and logging. Check all size arithmetic before allocation. A mapping reserves address space. Resident pages, copy-on-write dirties, file cache and peak process RSS need separate observations. Stream output blocks only if global pointer order and integrity checks are preserved.

| Storage | Purpose | Recovery |
|---|---|---|
| Registers, heap and anonymous mmap | Scratch and derived indexes | Drop and reconstruct. Bound retained capacity after outliers |
| tmpfs | Small temporary controls | Charge to memory. No cross-session dependency |
| Workspace filesystem | Larger temporary data, verified images and logs | Same-filesystem atomic publication. Can be lost on workspace disposal |
| Private Git | Source, plans, small licensed fixtures, canonical small outcomes and hashes | Rebuild from a pinned revision. Ignore binaries produced by local builds |
| Private retained archive | Future large capture bundles, versioned separately | Approve storage and restoration before collecting irreplaceable data. CI caches and expiring artifacts are insufficient |

Write in a fresh staging directory. Check write, flush, sync and close results, sync directories, validate content and publish without replacement, then sync the parent. Distinguish **failed before publication**, **visible with durability unknown** and **verified publication**. After a late error lock out automatic replacement, verify any visible destination, retry sync if possible, or quarantine by reference. Readers require the final manifest plus validation. Active mappings are immutable, even during an upgrade. A result can be visible and still fail its research checks.
