# Measuring one Forge executable

`observe.c` uses a separate Linux process. The target executable can run unchanged. The default collects final resource and I/O totals with no timed sampling. Use `--ms` for a time series and add `--tasks` only when thread imbalance matters. This supplements [watch](../fast/watch.c), which still provides host inventory.

## Reproduce from the repository root

```sh
make -C fast
cc -O3 -std=c17 -Wall -Wextra -Werror reuse/observe.c -o reuse/observe
d=$(mktemp -d)
fast/watch host >"$d/host.ndjson"
reuse/observe --ms 20 --tasks --pmu "$d/job.ndjson" count \
    fast/forge.trace count "$image" 3 8 200000 >"$d/result" 2>"$d/phases"
jq -s -f reuse/observe.jq "$d/job.ndjson"
sh reuse/check_observe.sh
sh reuse/bench_observe.sh >"$d/benchmark.ndjson"
sh reuse/bench_team.sh /path/to/Forge_2560/ca >"$d/teams.ndjson"
```

Set `image` to a verified immutable local LF snapshot. The final command requires the original private grid and reference result, OpenMP and AVX-512F/BW/VBMI. The benchmark scripts build their own observer in a temporary directory. Neither script changes system settings or evicts caches.

## The measurement contract

* Syntax is `observe [--ms 0..60000] [--tasks] [--pmu] NEWFILE LABEL COMMAND [ARG ...]`. Use a fresh file in a trusted directory. Creation is exclusive with mode 0600 subject to umask. Choose a short, nonsensitive label using ASCII letters, digits, period, underscore, plus or minus. The observer never logs program paths, command arguments, command names, environment variables or data values. The child's output and diagnostics remain separate. Keep those streams private.
* A begin record carries the PID, monotonic start, clock tick frequency and options. Optional samples record elapsed nanoseconds, RSS bytes, cumulative process CPU ticks, thread count and I/O. Thread entries include TID, start ticks, last reported processor, elapsed CPU ticks and context switches. The summary groups by TID and start ticks. It uses the last cumulative sample per task. Threads can start and finish between samples. Per-task ticks are quantized and may fall short of the final CPU time. TID reuse within one tick is ambiguous. Snapshot reads span an interval. At most 4,096 task entries are visited per snapshot. Inspect task skips, cap hits and null task lists before interpreting imbalance.
* The run record carries the exit status, signal, wait4 CPU totals, peak RSS in KiB, page faults, block counters, context switches, sampled thread maximum, skipped deadlines and observer CPU consumption through final collection. RSS from procfs can lag. Prefer wait4 peak RSS. The direct executable is the sampling target. Linux accounting can include children it waited for, so wrap the actual workload instead of a shell pipeline. The observer returns the child's status or 128 plus the signal. Command setup failures can yield 126 or 127. Invalid observer arguments return 2. Observer failures can return 125. If closing the log fails after a nonzero child exit, the original exit code is preserved.
* The child pauses on a pipe before exec while the observer opens its procfs I/O descriptor. A new open after exit failed with EACCES here. Holding the descriptor through waitid with WNOWAIT and reading it before wait4 captured even a five-byte, zero-sample write. The pipe contributes one read call with zero bytes. Negative counters or missing fields indicate unavailable information. `rchar` and `wchar` include logical transfer counts. `read_bytes` and `write_bytes` are Linux storage accounting and can differ sharply on cached reads, mmap faults, readahead and delayed writeback. They do not measure persistence.
* Wall time covers fork through observation of child exit, including the pre-exec handshake. Join the start timestamp to the PID and absolute monotonic timestamps in `forge.trace`. A phase's first and last times may span multiple calls. Do not assign the whole overlapping sample to that phase. The observer buffers log writes in 32 KiB. Read a completed file with `jq -s -f reuse/observe.jq`. The summary rejects mixed and truncated runs. No fsync is performed on disposable telemetry.
* The optional PMU path requests user-mode cycles, instructions, cache references and misses on the child and inherited execution. It uses independent counters with enabled and running time. Counters may multiplex, so raw counts alone can mislead. Results include errno when unavailable. A seccomp filter or unknown filter state conservatively disables the request. This sandbox reported a filter. No PMU counts or derived cache-miss estimates are claimed. That hardware path remains unverified here.

## Measurements in this sandbox

[Observer trial records](observe_bench.ndjson) cover eight rotating-order trials per mode. Each executed the same 200,000 scans over a synthetic 10,000-row LF image. The original watch wrapped every variant, including direct execution. Every trial returned 5,000 rows. The observer's CPU percentage is the median per-trial ratio to wall time for one core. It includes process setup. Wall measurements have overlapping ranges and do not isolate the true overhead of any single feature.

| Mode | Median outer wall ms | Range ms | Median scan ms | Observer CPU ms | Observer share of one core |
|---|---:|---:|---:|---:|---:|
| Direct | 271.02 | 248–356 | 263.37 | — | — |
| Final only | 280.73 | 264–365 | 263.00 | 1.65 | 0.57% |
| Process every 20 ms | 285.76 | 233–315 | 266.46 | 2.62 | 0.95% |
| Process and threads every 20 ms | 278.01 | 260–360 | 261.30 | 4.00 | 1.35% |

[One six-thread full ring](ring_profile.ndjson) took 1.450 s, consumed 7.892 CPU seconds and averaged 5.44 cores. Observed cumulative per-thread CPU ranged from 1.18 to 1.42 s. Two threads accounted for 204 of 234 involuntary switches by their last samples. The observer used 35.55 ms of CPU, captured 70 snapshots and skipped two deadlines. The process reported 6,486 logical read bytes, 135,168 storage bytes and one major fault. This single run does not identify the device or the cause of the scheduling differences.

[Six full-grid comparisons](team.ndjson) retained the complete periodic verifier at six threads. Three runs with the default OpenMP wait policy had median 1.480 s wall and 7.835 CPU seconds. Three passive-wait runs had median 1.381 s and 7.074 CPU seconds. All matched the archived result. Variance in the default runs exceeded the difference between medians. The policy remains an experiment, with no change to the default.

The native and ASan/UBSan checks each exercised 50,000 generated proc stat records, 50,000 truncations, 100,000 corrupt or random inputs and 50,000 decimal parser checks. Integration tests covered thread names containing parentheses and newlines, missing counters, short commands, truncated logs, refusal to overwrite, invalid options, exit codes and signal termination. Leak checks were disabled in this sandbox.
