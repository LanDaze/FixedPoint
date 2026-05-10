# FixedPoint Test Coverage Audit

This audit records the standalone C++ test coverage for the public FixedPoint package.

## Standalone Test Inventory

- `FixedPointPublicApiTest`: umbrella-header smoke, public namespace, type alias, layout trait, and fixed-point trait checks.
- `FixedPointCustomNamespaceTest`: verifies `FIXEDPOINT_NAMESPACE` can move the whole API into a custom namespace.
- `FixedPointSingleHeaderTest`: verifies the generated single header compiles without access to the split implementation headers.
- `FixedPointCoreTest`: arithmetic, constructors, wrap semantics, division edge cases, `mul_wide`, cross-frac ops, and Q16 division approximation budget sweeps.
- `FixedPointMathTest`: sqrt/invsqrt, trig, degree trig, singularity, precision-gate, and large-sample math checks.
- `FixedPointLutGenerationCheck`: Python-backed verification that generated LUT values match the committed header, registered when Python 3 is available.
- `FixedPointSingleHeaderGenerationCheck`: Python-backed verification that the committed single header matches `include/FixedPoint/FixedPoint.h`, registered when Python 3 is available.
- `FixedPointBenchmarkContractTest`: benchmark workload policy, fixed-only timed-run semantics, sink post-timing behavior, repeat-count behavior, phase checksum stability, sink consumption, and markdown report contract.

## Coverage Policy

- Core fixed-point behavior is covered by compile-time assertions and runtime checks.
- Math functions are checked against standard-library double baselines with explicit tolerances.
- Precomputed LUT tables are checked against the documented generator formulas when Python 3 is available.
- Benchmark report generation is treated as a public contract and verified through CTest.
- Performance numbers are not asserted as pass/fail behavior; only workload and report contract semantics are locked.

## Known Standalone Differences

- Precision audits are enforced as test gates instead of writing separate diagnostic reports by default.
- Benchmark report generation is handled by `FixedPointBenchmark`; benchmark contract semantics are validated separately by `FixedPointBenchmarkContractTest`.
- Standalone tests use the C++ standard library and local compiler/runtime, so performance comparisons must be made with matching compiler settings.
