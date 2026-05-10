# FixedPoint Benchmark Contract

This document records the public benchmark workload and report contract for `FixedPointBenchmark`.

## Default Workload

- `input_count=4096`
- `iterations=4*1024*1024`
- `runs=10`
- `warmup_runs=2`
- `inner_repeats=4`
- seed `0x4D5E6F77`

## Input Generation

- `A`: `StateA = (Seed ^ 0xA341316C) * 1664525 + 1013904223`, then `((StateA >> 8) & 0x1FFFF) - (1 << 16)`.
- `B`: `StateB = (Seed ^ 0xC8013EA4) * 22695477 + 1`, then `((StateB >> 10) & 0xFFFF) + 1`.

## Typed Input Sets

- same fracbits: `fixed_t<16>` / `fixed_t<16>`.
- mixed add/mul/compare: `fixed_t<24>` / `fixed_t<16>`.
- mixed div: `fixed_t<16>` / `fixed_t<10>`.

## Report Contract

- Binary fixed output type uses the operator result type, not a forced cast back to `fixed_t<16>`.
- Per-run timing rotates fixed/float/double order with `(RunIndex + Pass) % 3`.
- Benchmark index uses a bitmask path for power-of-two input counts, with the power-of-two branch outside the hot loop.
- Benchmark kernels use raw data pointers in the timed loop.
- Compare outputs avoid `std::vector<bool>` proxy storage and use byte storage for predictable cost.
- Integer benchmark inputs reuse the same raw `A/B` arrays, including edge values and non-zero div inputs.
- Fixed-only phase benchmark uses the timed-run sink pattern and reads `FixedA`.
- `FixedPointBenchmarkContractTest` locks the benchmark contract for default workload policy, phase checksum stability, fixed-only timed-run invocation counts, post-timing sink consumption, large repeat counts, observed phase sinks, and emitted markdown schema.

## Comparison Rule

Use only optimized builds for performance comparison. Debug or unoptimized standalone builds are not comparable to optimized benchmark reports.

Quick-run overrides are useful for verifying report generation, but they are not a valid performance baseline against the default workload.

## Verification Gates

- `FixedPointBenchmarkContractTest` is part of CTest and should pass on every standalone library test run.
- `FixedPointBenchmark` remains a report-producing executable.
