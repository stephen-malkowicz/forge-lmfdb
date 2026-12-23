# PRD 1 · Reproducible builds, testing and private releases

**Owner role** · Build and release maintainer  
**Priority** · P0. First milestone for every lane  
**User need** · A researcher should be able to check out the recorded revision on a fresh guest, run one offline command and know exactly which claims were checked, skipped or failed.

## First increment

1. Add a proposed `make doctor` report covering compiler and version, libc, actual include/link probes for json-c, curl, libcrypto, GMP, quadmath and OpenMP, shell programs, writable file publication, allowed CPU mask, ISA features, cgroup visibility, headroom, page size and temporary filesystem. Print precise missing-dependency remedies. No automatic downloads or privileged actions.
2. Add profile-specific build directories and compiler-generated `-MMD -MP` dependencies. Invalidate stale objects on a flag or compiler change. Propagate CPPFLAGS and libraries to helper compiles inside scripts. Build the portable set and a tiny external consumer of the public headers without workspace paths. Teach the consuming build the static link order.
3. Implement the [five red tests](Audit.md) for lost coverage, failed audit output, invalid manifest, forged probe and missing header dependency. Split the last two data checks into a strict evidence path while keeping legacy imports visibly limited. Require a failure on the baseline before each fix. Add expected result counts independently of printed success.
4. Define `make verify` as the future offline entry point. Dispatch the six current suite families in isolated trees, in deterministic order. Export run results to machine-readable JSON with suite, profile, elapsed time, coverage scope, skips and reason. Avoid executing aliases as separate suites. A requested required test missing a dependency blocks that profile.
5. Introduce a tested release manifest and recovery rehearsal. A candidate can be validated locally even if GitHub automation is unavailable.

**Excluded** · No account upgrade, public publishing, new service, mandatory container runtime or mandatory hosted CI for the offline workspace. Installing persistent runners or changing repository rules is outside this plan.

## Test strategy

| Frequency proposed | Content | Disposition |
|---|---|---|
| Local edit | Changed module units, adverse cases, formatting on touched lines, one tiny fixture | Exact regressions block the edit |
| Every research PR | Portable build, compiler warnings, shell syntax, miniature end-to-end replay, all [P0 invariants](Fitness.md), touched module and every dependent. Full offline matrix for shared format, Makefile or orchestration changes | Report tests selected and skipped. Suggested ≤10 min hosted target after a pilot |
| Full verification on demand | Current root test and fuzz, fast checks, reuse test, optimum test or deep, precision checks, lanes, independent proof and external grid when required. Test both serial and OpenMP builds | One aggregate verdict, red if required work is missing. Retain seed and smallest counterexample |
| Extended jobs after usage review | Sanitizers, independent leak check, coverage, compiler diversity, static analysis, targeted mutation, stress distributions, alternate precision and controlled thread scheduling | Start manually. Schedule only once cost and duration have been measured |
| Release or citation | Fresh extraction, stable-header consumer, portable and native parity, semantic graph comparison, recovery rehearsal, clean-room reproduction of promoted claims, performance review where relevant | No aggregate green by silently skipping a required architecture or proof |

Today the separate commands are `make test`, `make -C fast checks`, `make -C reuse test`, `make -C optimum test`, `sh precision/check.sh` and `sh lanes/check.sh`. Run root `make sanitize` and `make native` sequentially in clean independent trees. Expand `FULL_SAN=1` for the full alignment safety replay. The optional full ring requires [the pinned grid and ISA](../fast/Ring.md). Scope a release to capabilities actually tested. A generic build can omit that feature and must say so.

### Beyond fuzzing

| Technique | Concrete first cases |
|---|---|
| Unit and boundary | Checked byte-count arithmetic, invalid offsets, final alignment, empty slices, NaN, adjacent representable bounds, tie-to-even, duplicate labels, illegal moduli, signed endpoints and zero-width cuts |
| Independent differential | Scalar versus vector, direct GMP versus fused replay, prefix vs stream pack, expansion coefficients vs traces, exhaustive small subsets vs Möbius transform |
| Metamorphic | Reverse source order while preserving logical labels, vary grouping while keeping multiplicity, swap conjugates, change a fixed CRT lift, relabel a DAG topologically. State precisely which byte digests must change |
| Exhaustive and model | All 65,536 binary 4×4 supports over both fields, all four-row placements, small state machine for publication including late failures and repeated recovery |
| Mutation | Invert pivot check, drop a carry, change a strict inequality, move an occupied cell, skip an output pointer, remove a flush, corrupt a link, turn a missing coefficient into zero. Record killed, survived and reviewed equivalent mutants separately |
| Failure injection | Short read/write, EINTR, ENOSPC or /dev/full, FIFO timeout, source substitution, malformed final page, stale side index, delayed sync error, process death after rename, two competing publishers |
| Concurrency and lifetime | Repeat 1/2/3/6-worker reads, exclusive mutable owners, simultaneous drop prohibited, scheduler perturbations, bounded retained memory and a separate ThreadSanitizer job on a compatible host |
| Integration and restore | Offline snapshot to image, oracle, export and independently replayed KB observation. Restore on a clean checkout with no build cache. Assert old images still open and unknown versions fail |
| Formal boundary | Run pinned Lean explicitly with printed axioms and no placeholders for named finite lemmas. A proof replay validates exactly its stated premise list. Keep cubical checks scoped to their owning project |

### Toolchain decision

Use compiler warnings on every build. A throwaway GCC 14.2 build of root, fast, reuse and optimum passed `-O2 -Werror -Wformat=2 -Wformat-security -Wstrict-prototypes -Wundef -Wvla -Wwrite-strings -fno-common` in addition to the module flags. Make this a tested strict profile. Stage `-Wshadow`, `-Wmissing-prototypes` and conversion warnings on changed code with a reviewed baseline. Do not blanket-disable warnings to accommodate one file.

Run [GCC -fanalyzer](https://gcc.gnu.org/onlinedocs/gcc/Static-Analyzer-Options.html) at low optimization. The audit found no warnings in the root production sources under its chosen flags. Add [clang-tidy](https://clang.llvm.org/extra/clang-tidy/) with accurate compile commands, focused analyzer and bugprone checks, clang-format on changed lines, ShellCheck in the declared dialect and actionlint for future YAML. Keep GCC quadmath-specific oracles on GCC. Record clang-incompatible tests instead of masking them. Start gcov at branch and decision coverage for high-risk files. Pilot object-level line/branches-taken percentages were map 100/61.64, pack 96.07/66.67, audit 97.20/60 and fetch 48.99/32. The validator compiles fetch source separately, so merge by location before setting a baseline. Gate specified failure branches and new uncovered critical paths first. Use ASan and UBSan now, LeakSanitizer on an untraced host. Run thread and address sanitizers separately.

## Pilot on personal GitHub

1. First run the same script locally and archive the test list. Add a future manual workflow for trusted revisions with timeouts, concurrency cancellation, read-only contents permission and actions pinned to reviewed full commit SHAs. Disable persisted checkout credentials. No secrets or live queries in the test job. Never run untrusted PR code with elevated write permissions.
2. Start with one standard Linux x64 job, two build workers, a single pinned OS label and logged image and package versions. [GitHub documents](https://docs.github.com/en/actions/reference/runners/github-hosted-runners) 2 CPUs, 8 GB RAM and 14 GB SSD for the ordinary private Ubuntu x64 runner. Probe actual ISA. Expect no AVX-512 guarantee. Use a second compiler and separate hardware jobs only when justified.
3. Keep fixture checks offline after dependencies are prepared. The optional live canary is manually dispatched on trusted code in an approved network environment, sends only public filters, uses no private KB inputs and stops on rate limiting or challenges. Do not require a live reply to merge.
4. Estimate per cycle using sum of job durations times the applicable [runner prices](https://docs.github.com/en/billing/concepts/product-billing/github-actions), plus retained artifact storage. A planning example of 20 PRs × 6 minutes plus four full jobs × 15 minutes is 180 Linux runner-minutes before retries. This illustrates workload volume. Account entitlements remain unverified. Confirm actual compute allowance before enabling a schedule. Target seven-day diagnostic retention with logs capped at 10 MiB/job, never embedding raw data or environment dumps.
5. Because the [current ruleset is unenforced](Audit.md), use a reviewed branch and explicit checks tied to the exact head SHA. Recheck after any new commit. Make release qualification a separate fail-closed script even when merge protection becomes available. A convention alone cannot prevent a direct push. See [branch protection availability](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches/about-protected-branches) and [workflow security guidance](https://docs.github.com/en/actions/reference/security/secure-use).

## Release and rollback

The deployment unit is a private versioned source revision plus an optional portable Linux bundle. Include public headers, static libraries, CLIs, a small fixture, build flags, compiler and dependency versions, minimum ISA, format matrix, checksums, exact test receipt and known exclusions. Ship experimental tools separately. Native artifacts must be rebuilt on the target. Do not ship personal KB contents, large captures, auth material or raw runner logs.

Promote a candidate only after fresh unpack, checksum, compile/link consumer, sample replay, all required checks and a backwards-read trial. Record both release and dataset IDs. Keep last known good binaries and immutable prior manifests. On a mismatch freeze new promotion, stop issuing readers for the bad generation, point the next run at the previous pair and verify it in a new process. Never truncate an active mapping. Preserve the failed attempt with a minimal reproducer. A failed restore blocks release. [Actions artifacts](https://docs.github.com/en/actions/how-tos/writing-workflows/choosing-what-your-workflow-does/storing-and-sharing-data-from-a-workflow) are transient. Store approved releases and compact evidence in the private project.

**Exit** · Experiments E00 and E11 pass. All required fitness checks report explicit statuses. A rejected result cannot appear in the verified view. A fresh offline consumer can reproduce the previous and candidate fixtures.
