<!-- markdownlint-disable MD013 -->

# Benchmark Results

Human-readable ScopeTimer benchmark reporting. The machine-readable
history lives in `benchmarks/demo_benchmark_history.json`.

## Reproducing the benchmarks

```bash
cmake -S . -B build-review
cmake --build build-review --target demo_benchmark
cmake --build build-review --target demo_benchmark_matrix
```

`demo_benchmark` runs the direct enabled-vs-disabled benchmark for
`example/Benchmark.cpp`. `demo_benchmark_matrix` runs the full profile
matrix, appends `benchmarks/demo_benchmark_history.json`, and refreshes
this file with the latest snapshot.

Current runs measure elapsed time inside the executable using `steady_clock`, including sink setup and completed teardown. Subprocess startup and timeout polling are excluded. Timing method `steady-clock-v1` uses protocol 2 and fingerprint version 2; earlier measurements are retained in history but are not comparable.

## Current benchmark snapshot

- Recorded at: `2026-12-18T18:15:06+00:00`
- Commit: `f3799b2`
- Subject: fix(scopetimer): resolve review findings and correct benchmark timing
- Branch: `main`
- Dirty worktree: yes
- Config: `binary=./build-review/benchmark-build/Benchmark`, `build_dir=./build-review/benchmark-build`, `scenario=hotpath-bench`, `iterations=5`, `runs=8`, `threads=4`, `sink_bytes=4096`, `cxx_flags=-O3`
- Timing method: `steady-clock-v1`
- Comparison fingerprint: `b5211fe1cd9d5a0ea396ae14be30248940be88c3d32db1aabee40ac23452cfec`
- Comparison baseline: last benchmark checked in to `main`: `2026-09-17T11:53:55+00:00` on `c1a71f5`
- Delta source: per-record overhead when available, otherwise mean overhead.

## Benchmark host

- System: `macOS-27.2.1-arm64-arm-64bit-Mach-O` (arm64), Python `3.15.3`.
- CPU: `arm`, physical cores `None`, logical cores `18`.
- Memory: `24.00 GiB` (25769803776 bytes).
- Disk: `1.81 TiB` total, `835.42 GiB` free, `1022.72 GiB` used.
- Disk details: filesystem=`/dev/disk3s1s1`, mount_point=`/`, capacity=`56%`.

## Benchmark toolchain

- Compiler: `Apple clang version 21.0.0 (clang-2100.5.3.3)`.
- Compiler path: `/usr/bin/c++`.
- Benchmark binary SHA-256: `1c69644e3ab32115fe2ffdd7008523281466ded110fdcccfee9e6d614ecb3a9b`.

## Current speed breakdown

- Fastest single-thread measured configuration: Hot-path timer, null sink at `0.013us/record` (`13.292ns/record`).
- Fastest single-thread configuration settings: `SCOPE_TIMER_BENCH_SINK=NULL`, `SCOPE_TIMER_BENCH_TIMER=HOTPATH`, `SCOPE_TIMER_WALLTIME=0`.

| Configuration | Measurement | Cost per record | Nanoseconds per record | Mean overhead | Enabled mean | Key settings |
| --- | --- | --- | --- | --- | --- | --- |
| Standard timer, default sink | Single-thread estimate | `1.555us` | `1555.337ns` | `0.119461s` | `0.125750s` | default |
| Standard timer, wall time disabled | Single-thread estimate | `1.482us` | `1481.850ns` | `0.113816s` | `0.120167s` | `SCOPE_TIMER_WALLTIME=0` |
| Standard timer, null sink | Single-thread estimate | `0.032us` | `31.991ns` | `0.002457s` | `0.008987s` | `SCOPE_TIMER_BENCH_SINK=NULL`, `SCOPE_TIMER_WALLTIME=0` |
| Standard timer, buffered sink | Single-thread estimate | `0.049us` | `48.650ns` | `0.003737s` | `0.010322s` | `SCOPE_TIMER_BENCH_SINK=BUFFERED`, `SCOPE_TIMER_WALLTIME=0` |
| Standard timer, buffered sink (threaded stress) | Aggregate throughput cost | `0.249us` | `249.426ns` | `0.076625s` | `0.083500s` | `SCOPE_TIMER_BENCH_SINK=BUFFERED`, `SCOPE_TIMER_BENCH_SINK_BYTES=4096`, `SCOPE_TIMER_BENCH_THREADS=4`, `SCOPE_TIMER_WALLTIME=0` |
| Standard timer, async sink | Aggregate throughput cost | `0.010us` | `10.417ns` | `0.003200s` | `0.009945s` | `SCOPE_TIMER_BENCH_SINK=ASYNC`, `SCOPE_TIMER_BENCH_SINK_BYTES=65536`, `SCOPE_TIMER_BENCH_THREADS=4`, `SCOPE_TIMER_WALLTIME=0` |
| Hot-path timer, async sink | Aggregate throughput cost | `0.004us` | `4.305ns` | `0.001323s` | `0.008212s` | `SCOPE_TIMER_BENCH_SINK=ASYNC`, `SCOPE_TIMER_BENCH_SINK_BYTES=65536`, `SCOPE_TIMER_BENCH_THREADS=4`, `SCOPE_TIMER_BENCH_TIMER=HOTPATH`, `SCOPE_TIMER_WALLTIME=0` |
| Hot-path timer, null sink | Single-thread estimate | `0.013us` | `13.292ns` | `0.001021s` | `0.007538s` | `SCOPE_TIMER_BENCH_SINK=NULL`, `SCOPE_TIMER_BENCH_TIMER=HOTPATH`, `SCOPE_TIMER_WALLTIME=0` |

## Profile results

| Profile | Measurement | Cost per record | Mean overhead | Enabled mean | Log lines | Delta vs main baseline | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Standard timer, default sink | Single-thread estimate | `1.555us` | `0.119461s` (1901.191%) | `0.125750s` | `76807` | incomparable configuration | incomparable |
| Standard timer, wall time disabled | Single-thread estimate | `1.482us` | `0.113816s` (1794.673%) | `0.120167s` | `76807` | incomparable configuration | incomparable |
| Standard timer, null sink | Single-thread estimate | `0.032us` | `0.002457s` (37.677%) | `0.008987s` | `0` | incomparable configuration | incomparable |
| Standard timer, buffered sink | Single-thread estimate | `0.049us` | `0.003737s` (56.736%) | `0.010322s` | `76807` | incomparable configuration | incomparable |
| Standard timer, buffered sink (threaded stress) | Aggregate throughput cost | `0.249us` | `0.076625s` (1114.139%) | `0.083500s` | `307207` | incomparable configuration | incomparable |
| Standard timer, async sink | Aggregate throughput cost | `0.010us` | `0.003200s` (47.449%) | `0.009945s` | `307207` | incomparable configuration | incomparable |
| Hot-path timer, async sink | Aggregate throughput cost | `0.004us` | `0.001323s` (19.214%) | `0.008212s` | `307207` | incomparable configuration | incomparable |
| Hot-path timer, null sink | Single-thread estimate | `0.013us` | `0.001021s` (15.657%) | `0.007538s` | `0` | incomparable configuration | incomparable |

Full historical results remain in
`benchmarks/demo_benchmark_history.json`.

## Profile reference

The commands below rerun one profile at a time through
`scripts/benchmark_demo.py`. The harness handles the alternating
`SCOPE_TIMER=0` and `SCOPE_TIMER=1` passes for you; the `--env` flags
shown here are only the profile-specific knobs.

These examples use `binary=./build-review/benchmark-build/Benchmark`, `scenario=hotpath-bench`, `iterations=5`, `runs=8`, `threads=4`, and a default `sink_bytes=4096` for profiles that do not override it below.

### Standard timer, default sink

Baseline ScopeTimer cost with the normal synchronous sink and wall-clock timestamps enabled.

```bash
python3 scripts/benchmark_demo.py --binary ./build-review/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8
```

### Standard timer, wall time disabled

Standard timer with `SCOPE_TIMER_WALLTIME=0` so the report shows the cost of dropping `start=` and `end=` timestamp formatting.

```bash
python3 scripts/benchmark_demo.py --binary ./build-review/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_WALLTIME=0
```

### Standard timer, null sink

Standard timer routed to a no-op sink so the benchmark measures ScopeTimer framework overhead without output I/O.

```bash
python3 scripts/benchmark_demo.py --binary ./build-review/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=NULL --env SCOPE_TIMER_WALLTIME=0
```

### Standard timer, buffered sink

Single-thread run with the thread-buffered sink enabled to show how much caller-thread write overhead falls when flushes are batched.

```bash
python3 scripts/benchmark_demo.py --binary ./build-review/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=BUFFERED --env SCOPE_TIMER_WALLTIME=0
```

### Standard timer, buffered sink (threaded stress)

Multi-threaded buffered run that stresses contention and cross-thread flush behavior under the standard timer format.

```bash
python3 scripts/benchmark_demo.py --binary ./build-review/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=BUFFERED --env SCOPE_TIMER_BENCH_SINK_BYTES=4096 --env SCOPE_TIMER_BENCH_THREADS=4 --env SCOPE_TIMER_WALLTIME=0
```

### Standard timer, async sink

Multi-threaded run with the async sink so flush work moves to the background writer instead of the calling thread, using a 64 KiB handoff size to reduce enqueue frequency.

```bash
python3 scripts/benchmark_demo.py --binary ./build-review/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=ASYNC --env SCOPE_TIMER_BENCH_SINK_BYTES=65536 --env SCOPE_TIMER_BENCH_THREADS=4 --env SCOPE_TIMER_WALLTIME=0
```

### Hot-path timer, async sink

Low-overhead output-producing profile: hot-path timer format plus the async sink, measured under the threaded stress workload with a 64 KiB async handoff size.

```bash
python3 scripts/benchmark_demo.py --binary ./build-review/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=ASYNC --env SCOPE_TIMER_BENCH_SINK_BYTES=65536 --env SCOPE_TIMER_BENCH_THREADS=4 --env SCOPE_TIMER_BENCH_TIMER=HOTPATH --env SCOPE_TIMER_WALLTIME=0
```

### Hot-path timer, null sink

Hot-path timer routed to the no-op sink so the benchmark shows the floor for ScopeTimer's own bookkeeping without output I/O.

```bash
python3 scripts/benchmark_demo.py --binary ./build-review/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=NULL --env SCOPE_TIMER_BENCH_TIMER=HOTPATH --env SCOPE_TIMER_WALLTIME=0
```
