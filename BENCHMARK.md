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

Current runs measure elapsed time inside the executable using `steady_clock`, including sink setup and completed teardown. Subprocess startup and timeout polling are excluded. Fingerprint version 3 accounts for async backpressure: when the queue fills, producers wait for the writer. Queue waits count towards elapsed time. Earlier measurements remain in history with their original fingerprints.

## Current benchmark snapshot

- Recorded at: `2026-12-18T19:22:40+00:00`
- Commit: `df27cd6`
- Subject: perf(scopetimer): merge sink branch hints
- Branch: `main`
- Dirty worktree: yes
- Config: `binary=./build-async-matrix/benchmark-build/Benchmark`, `build_dir=./build-async-matrix/benchmark-build`, `scenario=hotpath-bench`, `iterations=5`, `runs=8`, `threads=4`, `sink_bytes=4096`, `cxx_flags=-O3`
- Timing method: `steady-clock-v1`
- Comparison fingerprint: `3966940ed8f3d3dae5a5924bc56799cb389ed0b52d7b3e38662c52b5a96b153f`
- Comparison baseline: last benchmark checked in to `main`: `2026-12-18T18:45:06+00:00` on `2e73aa7`
- Delta source: per-record overhead when available, otherwise mean overhead.

## Benchmark host

- System: `macOS-27.2.1-arm64-arm-64bit-Mach-O` (arm64), Python `3.15.3`.
- CPU: `Apple M5 Pro`, physical cores `18`, logical cores `18`.
- Memory: `24.00 GiB` (25769803776 bytes).
- Disk: `1.81 TiB` total, `843.20 GiB` free, `1014.94 GiB` used.
- Disk details: filesystem=`/dev/disk3s1s1`, filesystem_type=`apfs`, device_node=`/dev/disk3s1s1`, mount_point=`/`, capacity=`55%`, solid_state=`True`, internal=`True`, smart_status=`Verified`, bus_protocol=`Apple Fabric`.

## Benchmark toolchain

- Compiler: `Apple clang version 21.0.0 (clang-2100.5.3.3)`.
- Compiler path: `/usr/bin/c++`.
- Benchmark binary SHA-256: `6c3b44fa3aa45b7bdf2c305d81fea38638ed4a76c8f898d6ad4e4998633bba07`.

## Current speed breakdown

- Fastest single-thread measured configuration: Hot-path timer, null sink at `0.028us/record` (`27.654ns/record`).
- Fastest single-thread configuration settings: `SCOPE_TIMER_BENCH_SINK=NULL`, `SCOPE_TIMER_BENCH_TIMER=HOTPATH`, `SCOPE_TIMER_WALLTIME=0`.

| Configuration | Measurement | Cost per record | Nanoseconds per record | Mean overhead | Enabled mean | Key settings |
| --- | --- | --- | --- | --- | --- | --- |
| Standard timer, default sink | Single-thread estimate | `1.698us` | `1698.262ns` | `0.130438s` | `0.136828s` | default |
| Standard timer, wall time disabled | Single-thread estimate | `1.550us` | `1550.490ns` | `0.119088s` | `0.125368s` | `SCOPE_TIMER_WALLTIME=0` |
| Standard timer, null sink | Single-thread estimate | `0.032us` | `32.376ns` | `0.002487s` | `0.008950s` | `SCOPE_TIMER_BENCH_SINK=NULL`, `SCOPE_TIMER_WALLTIME=0` |
| Standard timer, buffered sink | Single-thread estimate | `0.048us` | `47.822ns` | `0.003673s` | `0.010148s` | `SCOPE_TIMER_BENCH_SINK=BUFFERED`, `SCOPE_TIMER_WALLTIME=0` |
| Standard timer, buffered sink (threaded stress) | Aggregate throughput cost | `0.259us` | `259.012ns` | `0.079570s` | `0.086445s` | `SCOPE_TIMER_BENCH_SINK=BUFFERED`, `SCOPE_TIMER_BENCH_SINK_BYTES=4096`, `SCOPE_TIMER_BENCH_THREADS=4`, `SCOPE_TIMER_WALLTIME=0` |
| Standard timer, async sink | Aggregate throughput cost | `0.011us` | `10.665ns` | `0.003276s` | `0.010238s` | `SCOPE_TIMER_BENCH_SINK=ASYNC`, `SCOPE_TIMER_BENCH_SINK_BYTES=65536`, `SCOPE_TIMER_BENCH_THREADS=4`, `SCOPE_TIMER_WALLTIME=0` |
| Hot-path timer, async sink | Aggregate throughput cost | `0.007us` | `6.593ns` | `0.002025s` | `0.008893s` | `SCOPE_TIMER_BENCH_SINK=ASYNC`, `SCOPE_TIMER_BENCH_SINK_BYTES=65536`, `SCOPE_TIMER_BENCH_THREADS=4`, `SCOPE_TIMER_BENCH_TIMER=HOTPATH`, `SCOPE_TIMER_WALLTIME=0` |
| Hot-path timer, null sink | Single-thread estimate | `0.028us` | `27.654ns` | `0.002124s` | `0.008312s` | `SCOPE_TIMER_BENCH_SINK=NULL`, `SCOPE_TIMER_BENCH_TIMER=HOTPATH`, `SCOPE_TIMER_WALLTIME=0` |

## Profile results

| Profile | Measurement | Cost per record | Mean overhead | Enabled mean | Log lines | Delta vs main baseline | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Standard timer, default sink | Single-thread estimate | `1.698us` | `0.130438s` (2045.056%) | `0.136828s` | `76807` | incomparable configuration | incomparable |
| Standard timer, wall time disabled | Single-thread estimate | `1.550us` | `0.119088s` (1898.285%) | `0.125368s` | `76807` | incomparable configuration | incomparable |
| Standard timer, null sink | Single-thread estimate | `0.032us` | `0.002487s` (38.572%) | `0.008950s` | `0` | incomparable configuration | incomparable |
| Standard timer, buffered sink | Single-thread estimate | `0.048us` | `0.003673s` (56.746%) | `0.010148s` | `76807` | incomparable configuration | incomparable |
| Standard timer, buffered sink (threaded stress) | Aggregate throughput cost | `0.259us` | `0.079570s` (1157.767%) | `0.086445s` | `307207` | incomparable configuration | incomparable |
| Standard timer, async sink | Aggregate throughput cost | `0.011us` | `0.003276s` (47.069%) | `0.010238s` | `307207` | incomparable configuration | incomparable |
| Hot-path timer, async sink | Aggregate throughput cost | `0.007us` | `0.002025s` (29.518%) | `0.008893s` | `307207` | incomparable configuration | incomparable |
| Hot-path timer, null sink | Single-thread estimate | `0.028us` | `0.002124s` (34.347%) | `0.008312s` | `0` | incomparable configuration | incomparable |

Full historical results remain in
`benchmarks/demo_benchmark_history.json`.

## Profile reference

The commands below rerun one profile at a time through
`scripts/benchmark_demo.py`. The harness handles the alternating
`SCOPE_TIMER=0` and `SCOPE_TIMER=1` passes for you; the `--env` flags
shown here are only the profile-specific knobs.

These examples use `binary=./build-async-matrix/benchmark-build/Benchmark`, `scenario=hotpath-bench`, `iterations=5`, `runs=8`, `threads=4`, and a default `sink_bytes=4096` for profiles that do not override it below.

### Standard timer, default sink

Baseline ScopeTimer cost with the normal synchronous sink and wall-clock timestamps enabled.

```bash
python3 scripts/benchmark_demo.py --binary ./build-async-matrix/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8
```

### Standard timer, wall time disabled

Standard timer with `SCOPE_TIMER_WALLTIME=0` so the report shows the cost of dropping `start=` and `end=` timestamp formatting.

```bash
python3 scripts/benchmark_demo.py --binary ./build-async-matrix/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_WALLTIME=0
```

### Standard timer, null sink

Standard timer routed to a no-op sink so the benchmark measures ScopeTimer framework overhead without output I/O.

```bash
python3 scripts/benchmark_demo.py --binary ./build-async-matrix/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=NULL --env SCOPE_TIMER_WALLTIME=0
```

### Standard timer, buffered sink

Single-thread run with the thread-buffered sink enabled to show how much caller-thread write overhead falls when flushes are batched.

```bash
python3 scripts/benchmark_demo.py --binary ./build-async-matrix/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=BUFFERED --env SCOPE_TIMER_WALLTIME=0
```

### Standard timer, buffered sink (threaded stress)

Multi-threaded buffered run that stresses contention and cross-thread flush behavior under the standard timer format.

```bash
python3 scripts/benchmark_demo.py --binary ./build-async-matrix/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=BUFFERED --env SCOPE_TIMER_BENCH_SINK_BYTES=4096 --env SCOPE_TIMER_BENCH_THREADS=4 --env SCOPE_TIMER_WALLTIME=0
```

### Standard timer, async sink

Multi-threaded run with the async sink so flush work moves to the background writer instead of the calling thread, using a 64 KiB handoff size to reduce enqueue frequency. Producers wait when the queue is full.

```bash
python3 scripts/benchmark_demo.py --binary ./build-async-matrix/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=ASYNC --env SCOPE_TIMER_BENCH_SINK_BYTES=65536 --env SCOPE_TIMER_BENCH_THREADS=4 --env SCOPE_TIMER_WALLTIME=0
```

### Hot-path timer, async sink

Low-overhead output-producing profile: hot-path timer format plus the async sink, measured under the threaded stress workload with a 64 KiB async handoff size. Producers wait when the queue is full.

```bash
python3 scripts/benchmark_demo.py --binary ./build-async-matrix/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=ASYNC --env SCOPE_TIMER_BENCH_SINK_BYTES=65536 --env SCOPE_TIMER_BENCH_THREADS=4 --env SCOPE_TIMER_BENCH_TIMER=HOTPATH --env SCOPE_TIMER_WALLTIME=0
```

### Hot-path timer, null sink

Hot-path timer routed to the no-op sink so the benchmark shows the floor for ScopeTimer's own bookkeeping without output I/O.

```bash
python3 scripts/benchmark_demo.py --binary ./build-async-matrix/benchmark-build/Benchmark --scenario hotpath-bench --iterations 5 --runs 8 --env SCOPE_TIMER_BENCH_SINK=NULL --env SCOPE_TIMER_BENCH_TIMER=HOTPATH --env SCOPE_TIMER_WALLTIME=0
```
