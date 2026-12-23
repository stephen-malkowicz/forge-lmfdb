# Baseline and audit findings

**23 December 2026 · Private · Planning record**  
Scope is [Forge 757d1ba](https://github.com/stephen-malkowicz/forge-lmfdb/tree/757d1ba11c87d966a4c276d12e79770c07a7ee3f). The test tree combined the previously retrieved 4b54167 archive with the seven precision files used in 757d1ba. All destructive tests ran on throwaway copies. No configuration or implementation changes were made. [Baseline.json](Baseline.json) contains the machine-readable observations and all 15 timed scan batches.

## What we reproduced

A stock build of the snapshot failed here because `json-c/json.h` was missing. The runtime library was present. We used the previously staged Debian development headers, `CPPFLAGS=-I<include>`, `C_INCLUDE_PATH=<include>` and `JSON_LIBS=-l:libjson-c.so.5`. This is evidence for making dependency detection explicit. Never assume that a developer's home directory or staged headers exist on another runner.

| Check | Elapsed here | Outcome and limits |
|---|---:|---|
| `make -j2 test` | 2.90 s | Offline workflow, rounding, sample controls, KB and independent support ranks passed |
| `make -C fast -j2 checks` | 45.37 s | Prefix and streaming packs, fault injection, scalar and vector checks, stage, coverage and alignment passed |
| `make -C reuse -j2 test` | 31.80 s | Arithmetic, audit and observation checks passed |
| `make -C optimum -j2 test` | 43.03 s | Both staged graphs, four CLI modes, random DAG, scratch and guard-page tests passed |
| `sh precision/check.sh` | 8.24 s | Original native and sanitized outputs matched. See the surviving mutation below |
| `sh lanes/check.sh` | 35.33 s | Default finite lanes passed. The script skipped Lean on PATH |
| Explicit Lean 4.19.0 on [Layer.lean](../lanes/crossing/Layer.lean) | Separate | A staged toolchain compiled the file successfully. Its two printed axiom sets contain only propext, Classical.choice and Quot.sound or a subset |
| `sh fast/check_ring.sh "$GRID"` and a separate three-worker verifier | Separate | 32 small scalar controls and rejection checks passed. All 16 complete rings agreed with the digest-pinned [external fixture](../fast/Ring.md) |

These are single wall-clock observations with two build jobs and OMP_NUM_THREADS=2 unless indicated. Some scripts select their own options. They are sizing evidence. This run did not execute every deep mode, the entire root fuzz/sanitizer suite, or a hosted workflow. Lean checks a finite implication in the supplied context. The full research argument is open.

### Performance evidence

| Workload | Evidence | Planning consequence |
|---|---|---|
| New `make -s bench` | 10,000 synthetic rows. 2,000 warm scans in 2.00521 ms native vs 17.571085 ms scalar at the median. 8.76×. One pack 31.53 ms, one validated open 2.08 ms. Zero reported reader major faults | Separate one-shot, prepared, cold-process and genuinely cold-media results. The scan column is just 80,000 bytes |
| Archived [pack trace](../fast/README.md) | Median 40.23 ms on workspace, of which parsing was 11.08 ms and preliminary validation/fill 8.26 ms. Subsequent map 5.32 µs, digest/first touch about 2.34 ms | Retain verified views. Profile decode and output before tuning mapping calls |
| [Range trials](../fast/RANGE.md) | Fresh sorted index first won at 256 varying intervals for nine values, 1,024 for the other control | Estimate break-even per distribution and reuse count |
| [Staged graph](../optimum/README.md) | 19 exact signed readings, 38 raw pointers, 1,140 gates and live widths 16/16 after 380/760 gates | Regression fixture only. The 380 optimum is menu-specific. A faster replay cannot lower its proof price |
| [Replay trace](../optimum/replay.ndjson) | With 64 repeated UINT32_MAX inputs, mixed took 242.384 µs total vs 158.478 µs plain. Mixed preparation alone used 161.713 µs. A different warm small-prime trial recorded 9.507 µs mixed | Repeat the same fixtures and sink across policies before choosing defaults |
| [Prefix](../optimum/Wide.md) and [ring](../fast/Ring.md) | 10.603 ms for 1M uniform labels with retained scratch. Fast ring median 1.426 s with six workers and 1.844 s with nine, ranges overlap | Test skew, scratch retention and thread scaling independently. Neither nine CPUs nor a single high throughput figure fixes the worker count |

Two fresh builds of the real three-label image matched byte for byte at 6,119 bytes. It has 289 positive ordinates, 220 integral slots out of 300, and one eligible rational row in the sample probe. It is a regression fixture with essentially no inferential power for population entropy.

## Reproduced failures and missing controls

| Severity | Reproduction in a disposable checkout | Decision |
|---|---|---|
| P0 | Reverse `c.p==p` to `c.p!=p` in the pivot guard in [hecke.c](../precision/hecke.c). The reported recovery changed from 46/96 to 0/96 and 618 rectangles to zero. [check.sh](../precision/check.sh) still returned 0 for both builds | Pin independent expected counts and test that this mutant dies |
| P0 | With a valid sample image, `./lf-audit image.lfm sample/zeta.json sample/dirichlet5.json >/dev/full` returned 0. The analogous summary returned 1 | Check final output flush and file closure. Require a validated audit record before publishing |
| P0 for evidence | The real two-row character page with its correct digest but manifest rows 999, start 500 and stop “fiction” completed [examples/run.sh](../examples/run.sh) | Validate semantics and explicitly type legacy imports |
| P0 for evidence | [KB import](../kb/import.sh) accepted the three-row probe edited to p=4 with weight_missing=399. The C probe rejects p=4 with exit 2. Relocating the one occupied cell also survives summary-only checks | The current adapter documents navigation. Require independent replay to promote any numerical claim |
| P1 | `make -n -W src/meter.h all` produced no work after building even though main, map and pack include the header | Generate dependencies and key build directories on flags and toolchain |
| P1 | [Capture](../src/fetch.c) syncs files and staging directory, then renames without a final parent sync. [Image publication](../src/map.c) can fail after the destination appears | Expose publication states, test crash windows and recover without deleting a visible result |
| P1 | File readers check regular files after open in several paths. A FIFO with no writer can block at open. The precision reader already uses nonblocking flags | Test a bounded-time FIFO rejection and use a uniform input contract |

P0 here blocks a new claim of verified research evidence. It need not stop exploratory local work on clearly labeled results.

## Environment and capability boundary

**This session.** Debian 13, AMD EPYC 9V74 guest, x86-64, GCC 14.2, nine logical CPUs in affinity 0–8, 4 KiB pages, about 9.73 GiB visible RAM, no swap, around 9.17 GiB free on the workspace at measurement. The host model string is not a core allocation. AVX2, AVX-512F/BW/VBMI and IFMA are exposed. Cgroup CPU, memory and process limits were not readable. Neither visible RAM nor tmpfs capacity promises headroom. /tmp and /dev/shm use RAM. /workspace is ext4 here. Performance counters and lscpu topology cannot be prerequisites.

GCC, Make, binutils, gcov, jq, strace, taskset, GMP, curl, OpenSSL and zstd were available. Clang, clang-tidy, clang-format, ShellCheck, actionlint, cppcheck, Valgrind, perf, Docker, Podman and lcov were absent from PATH. A minimal LeakSanitizer run failed under tracing. The default shell network allowlist excludes the LMFDB and ordinary GitHub API endpoints. A browser or research search result does not give the C process live egress. No direct live capture was attempted from that shell in this audit.

**Personal GitHub.** Verified the private project, default main, Actions enabled with all actions allowed, full-SHA pinning not forced, read-only contents/packages default token, cross-repo workflow access off, retention setting 90 days, no configured self-hosted runners and the Actions getting-started page. No active rulesets were listed. GitHub explicitly warns that rulesets will not be enforced for this private repository in its present setup. No protection was assumed. The personal connector returned 404 and gh had no login. The signed-in personal browser had access. No upgrade, credential change, runner registration, workflow execution or billing change was made. Remaining included compute, account spend and future network access are unknown.

**Keep the distinction.** The guest, hosted CI, browser and a future controlled benchmark host have different permissions and capacity. The [release plan](Delivery.md) works with an offline snapshot and no dedicated host.
