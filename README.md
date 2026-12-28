# Forge LMFDB

Run repeatable numerical experiments on [LMFDB L-functions](https://www.lmfdb.org/L/). The C client saves bounded JSON captures. The packer builds an immutable, 64-byte-aligned column store. A Forge research kernel can open one verified mapping and scan it repeatedly without a JSON parser or network connection.

This standalone research module exposes a versioned C interface. Fetching, packing, reading, precision auditing and numerical analysis run in C. The knowledge-base adapter uses shell and jq. The project has no Python dependency.

## Four Leaves

Use the [Four Leaves guide](docs/four-leaves.md) to check a theorem, query the 16 dated lessons, or run an exact arithmetic experiment. This companion has its own offline build. The existing C tools still build with `make` alone.

```sh
make leaves-build
bash tools/four-leaves day 36
bash tools/four-leaves stage 4
bash tools/four-leaves gap 3
```

At three arithmetic gates the maximum output is **16** and the smallest unattainable number is **7**. The two numbers answer different questions. The [Cubical Agda development](formal/FourLeaves/FourLeaves.agda) defines the gate model and proves the general results. The SQLite index provides navigation and the command line checks its freshness.

On Debian 13 the additional packages are `agda-bin jq sqlite3`. The formal project needs only Agda builtins. See the [agent handoff](HANDOFF.md), [repository instructions](AGENTS.md) and [contribution requirements](CONTRIBUTION.md).

## First C run

Use little-endian 64-bit Linux, GCC, GNU Make and binutils, glibc, libcurl, OpenSSL, json-c, GMP and jq. On Debian 13 the build dependencies include `build-essential libcurl4-openssl-dev libssl-dev libjson-c-dev libgmp-dev jq`. The differential tests use GCC's libquadmath. The core reader itself only links libcrypto.

```sh
make -j2
make test
run=$(sh examples/run.sh)
cat "$run/summary.json" "$run/precision.json"
./forge-lf show "$run/data.lfm" 1-1-1.1-r0-0-0
./forge-lf count "$run/data.lfm" 0 10
jq '.records[] | [.label,.z1_binary64,.zero_count]' "$run/overlay.json"
```

The included [two archived pages](sample/) contain **3 real labels, 289 positive zero ordinates and 300 coefficient slots**. Two labels have a first positive ordinate below 10. The probe accepts only one rational row, so this tiny set tests inclusion rules. Each run gets a fresh directory under `work/`. The pipeline checks the sources, packs, verifies the mapping, audits decimal rounding, exports JSONL and links the probe to a knowledge-base overlay. A successful run ends with a checksum file. Use the returned directory only after the script succeeds.

## Capture a new sample

```sh
mkdir -p snapshots
./lfetch snapshots/characters5 --degree 1 --conductor 5 --primitive 1 --rational 0
run=$(sh examples/run.sh snapshots/characters5)
cat "$run/summary.json"
```

Choose narrow filters. The public [API](https://www.lmfdb.org/api/) caps a page at 100 results and a query around 10,000 results. The client requests one page by default, checks filters, identifiers and offsets, and never retries an HTML challenge. Consult [capture guidance](docs/fetch.md) for pagination and provenance. Broad queries may time out. Keep the original pages with their manifest.

For an existing set of API JSON pages, use the original order. Each page must be a JSON object with `table` equal to `lfunc_lfunctions` and 1–100 rows in `data`.

```sh
./forge-lf pack work/my.lfm sample/zeta.json sample/dirichlet5.json
./forge-lf verify work/my.lfm sample/zeta.json sample/dirichlet5.json
./lf-audit work/my.lfm sample/zeta.json sample/dirichlet5.json
./forge-lf rows work/my.lfm
./forge-lf probe work/my.lfm 2 3 3
```

The pack command refuses to overwrite a name. The standalone commands require an existing parent directory. For higher-precision work consult the raw JSON and the [numeric contract](docs/format.md). The mapped zero columns contain binary64 approximations.

## Connect to the research program

[The checked overlay](sample/verified-overlay.json) links the replay to Pincer edition 0.11 and DB64 through source digests, task identifiers and backlinks. These links support navigation and audit. They leave proof status and the original stores untouched.

```sh
PC=/path/to/Pincer_Cost_KB.json DB64=/path/to/DB64_Lanes.csv \
  P=2 Q=3 MOD=3 sh examples/run.sh
```

An unpinned run works without either local store and marks both as unverified. See the [KB adapter](kb/README.md) for joins against another capture. Never feed locally generated rows to the KB as database observations.

For a nontrivial, fully offline arithmetic control, generate 99 quadratic characters over the odd primes through 541. This example derives values by marking squares and stays outside the LMFDB index.

```sh
make control
d=$(mktemp -d)
./control > "$d/control.json"
./forge-lf pack "$d/control.lfm" "$d/control.json"
./forge-lf probe "$d/control.lfm" 2 3 2
./forge-lf probe "$d/control.lfm" 2 3 3
```

Changing the modulus from 2 to 3 separates the signs of nonzero coefficients. The number of occupied cells goes from 2 to 5 and the support rank over each tested field goes from 1 to 2. [Probe definitions](docs/probe.md) distinguish empirical entropy, rank of a binary support matrix and analytic order of vanishing.

## Develop and verify

| Command | Purpose |
| --- | --- |
| `make example` | Build [a direct reader](examples/scan.c) against `libforgelf.a` and [lf.h](src/lf.h) |
| `make test` | Run the offline regression suite, exact rank cross-checks, full workflow and map reuse check |
| `make fuzz` | Run seeded mutation tests, randomized numeric oracles and KB properties |
| `make sanitize` | Clean rebuild and execute tests and fuzzing with ASan and UBSan |
| `make native` | Clean local CPU build and rerun tests and fuzzing |
| `make bench` | Compare scalar and SIMD counts on the same 10,000-row synthetic image |

Run the two clean rebuilds sequentially. Finish with the desired build, for example `make native`. Use `make clean && make` to return to the portable build. Keep fast-math disabled. See [verification, benchmark and sandbox limits](docs/validation.md).

## Data credit

The LMFDB Collaboration, [The L-functions and modular forms database](https://www.lmfdb.org/), accessed 23 December 2026. Data pages for [zeta](https://www.lmfdb.org/L/data/1-1-1.1-r0-0-0), [5.2](https://www.lmfdb.org/L/data/1-5-5.2-r1-0-0) and [5.3](https://www.lmfdb.org/L/data/1-5-5.3-r1-0-0). Each archived response retains its query and timestamp. Follow the [LMFDB citation guidance](https://www.lmfdb.org/citation) when publishing results.
