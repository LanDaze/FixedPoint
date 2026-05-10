# FixedPoint

English | [简体中文](README.zh-CN.md)

FixedPoint is a standalone C++20 header-only fixed-point math library for deterministic integer-domain calculations.

It is designed for code that needs reproducible arithmetic behavior across platforms and compilers, especially simulation, gameplay, lockstep-style logic, and benchmarkable numeric kernels. The core type is `fixedpoint::fixed_t<FracBits>`: a signed 32-bit fixed-point value with a compile-time fractional-bit count in `[1, 30]`.

## Features

- Header-only C++20 library.
- Public API under the `fixedpoint` namespace by default.
- `FixedPoint.h` is the only public include entry; implementation headers are internal.
- Optional single-header distribution for copy-based integrations.
- Configurable fractional precision on signed 32-bit fixed-point storage.
- Explicit wrap, saturation, and cross-fracbits arithmetic contracts.
- Compile-time construction from floating constants through `fixedpoint::FromFloat`.
- Cross-fracbits arithmetic and comparison.
- Integer bridge operators for `std::int32_t`, `std::uint32_t`, `std::int64_t`, and `std::uint64_t`.
- `Sqrt`, `InvSqrt`, `Sin`, `Cos`, `Tan`, `DegreesToRadians`, `SinDegrees`, `CosDegrees`, and `TanDegrees`.
- Standalone CMake tests and benchmark runner.

## Requirements

- C++20 compiler.
- CMake 3.20 or newer for the included tests and benchmark.
- Two's-complement signed integers and arithmetic right shift for signed integers. These assumptions are checked by compile-time assertions.

## Quick Start

Add `include/` to your compiler include path and include the public header:

```cpp
#include <FixedPoint/FixedPoint.h>

#include <cstdint>

int main()
{
    using fixedpoint::fixed_t;
    using fixedpoint::FromFloat;

    constexpr fixed_t<16> one = FromFloat<16>(1.0);
    constexpr fixed_t<16> half = FromFloat<16>(0.5);
    constexpr fixed_t<16> sum = one + half;

    static_assert(sum.raw_value() == FromFloat<16>(1.5).raw_value());

    const fixed_t<16> root = fixedpoint::Sqrt(FromFloat<16>(4.0));
    const fixed_t<30> sine = fixedpoint::Sin(FromFloat<16>(0.25));

    (void)root;
    (void)sine;
    return 0;
}
```

## CMake Integration

When using this directory directly:

```cmake
add_subdirectory(path/to/FixedPoint)
target_link_libraries(your_target PRIVATE FixedPoint)
```

`FixedPoint` is an `INTERFACE` target. Linking it adds the include directory and requires C++20 for the consuming target.

When FixedPoint is included through `add_subdirectory()` from another project, tests and benchmarks are disabled by default so the dependency does not add extra executables to the parent build.

Available CMake options:

- `FIXEDPOINT_BUILD_TESTS`: build CTest test executables. Defaults to `ON` only when FixedPoint is the top-level CMake project.
- `FIXEDPOINT_BUILD_BENCHMARKS`: build `FixedPointBenchmark`. Defaults to `ON` only when FixedPoint is the top-level CMake project.

For a copied header-only integration, prefer generating and copying the single header:

```powershell
python .\tools\generate_single_header.py --include-root .\include --entry .\include\FixedPoint\FixedPoint.h --write .\single_include\FixedPoint\FixedPoint.h
```

Then copy `single_include/FixedPoint/FixedPoint.h` into your project and include that copied file directly. Compile the consuming target as C++20.

## Namespace Customization

The public API uses the `fixedpoint` namespace by default. To place a copied single-header integration into a project namespace, edit the copied header's default namespace:

```cpp
#ifndef FIXEDPOINT_NAMESPACE
#define FIXEDPOINT_NAMESPACE YourProject::FixedPoint
#endif
```

Alternatively, define `FIXEDPOINT_NAMESPACE` before including the header from a wrapper:

```cpp
#pragma once

#define FIXEDPOINT_NAMESPACE YourProjectFixedPoint
#include "ThirdParty/FixedPoint.h"
```

## Core Type

`fixedpoint::fixed_t<FracBits>` stores a signed 32-bit raw value.

```cpp
using q16 = fixedpoint::fixed_t<16>;

constexpr q16 value = fixedpoint::FromFloat<16>(1.25);
static_assert(value.raw_value() == 81920);
```

`FracBits` must be in `[1, 30]`. The scale is `1 << FracBits`, so Q16 stores `1.0` as raw `65536`.

## Construction And Conversion

Integer construction is explicit:

```cpp
fixedpoint::fixed_t<16> two(std::int32_t(2));
```

Floating constructors are intentionally deleted. Use `FromFloat` for compile-time constants:

```cpp
constexpr auto pi = fixedpoint::FromFloat<16>(3.1415926536);
```

Runtime floating conversion is not provided by the core API. If you need it, convert in application code and make the rounding policy explicit.

Convert back to floating point with explicit casts:

```cpp
double as_double = static_cast<double>(pi);
float as_float = static_cast<float>(pi);
```

Use `fixedpoint::fixed_cast<ToFracBits>(value)` to align values between fixed-point formats. Increasing fracbits left-shifts the raw value with 32-bit wrap semantics; decreasing fracbits uses arithmetic right shift, not rounding.

## Arithmetic Contracts

The library prioritizes deterministic integer-domain behavior over saturating arithmetic everywhere.

- Addition, subtraction, negation, multiplication, and integer scaling use defined low-32-bit wrap semantics.
- Fixed-point division by zero saturates to `std::numeric_limits<std::int32_t>::max()` for non-negative numerators and `std::numeric_limits<std::int32_t>::min() + 1` for negative numerators.
- Integer division by zero follows the same saturation rule.
- Integer bridge operators preserve the fixed-point operand's fracbits.

Cross-fracbits operators have fixed result-type rules:

| Operation | Result type | Alignment rule |
| --- | --- | --- |
| `a + b`, `a - b` | `fixed_t<min(A, B)>` | Both operands align to the smaller fracbits before wrapping add/subtract. |
| `a * b` | `fixed_t<min(A, B)>` | The 64-bit product is downscaled to the smaller fracbits, then narrowed with low-32-bit wrap. |
| `a / b` | `fixed_t<A>` | Division keeps the numerator fracbits and saturates on zero denominator or quotient overflow. |
| `mul_wide(a, b)` | `fixed_t<clamp(A + B, 1, 30)>` | Preserves more fractional precision than `operator*`, then narrows with low-32-bit wrap. |
| comparisons | `bool` | Raw values promote to an `std::int64_t` comparison scale for the larger fracbits. |

Compound assignment (`+=`, `-=`, `*=`, `/=`) first applies the matching operator, then converts the result back to the left-hand type.

These contracts are covered by compile-time assertions and runtime tests.

## Math Functions

Math helpers are available from `FixedPoint.h`.

```cpp
constexpr auto four = fixedpoint::FromFloat<16>(4.0);
constexpr auto two = fixedpoint::Sqrt(four);

auto angle = fixedpoint::FromFloat<16>(0.5);
auto s = fixedpoint::Sin(angle);       // returns fixed_t<30>
auto c = fixedpoint::Cos(angle);       // returns fixed_t<30>
auto t = fixedpoint::Tan(angle);       // returns fixed_t<16>

auto deg = fixedpoint::FromFloat<16>(45.0);
auto radians = fixedpoint::DegreesToRadians(deg);
auto td = fixedpoint::TanDegrees(deg); // returns fixed_t<16>
```

| Function | Result type | Contract |
| --- | --- | --- |
| `Sqrt(x)` | `fixed_t<F>` | Returns `0` for `x <= 0`; otherwise deterministic integer/LUT approximation. |
| `InvSqrt(x)` | `fixed_t<F>` | Returns `0` for `x <= 0`; tiny positive inputs may saturate to `std::numeric_limits<std::int32_t>::max()`. |
| `Sin(x)`, `Cos(x)` | `fixed_t<30>` | Radian input; LUT-backed deterministic approximation. |
| `Tan(x)` | `fixed_t<F>` | Radian input; saturates near odd multiples of `pi/2` and keeps sign across the singularity. |
| `DegreesToRadians(x)` | `fixed_t<F>` | Degree input; deterministic fixed-point conversion. |
| `SinDegrees(x)`, `CosDegrees(x)` | `fixed_t<30>` | Degree input; LUT-backed deterministic approximation. |
| `TanDegrees(x)` | `fixed_t<F>` | Degree input; saturates near odd multiples of `90` degrees and keeps sign across the singularity. |

The trigonometric functions are deterministic approximations, not exact transcendental evaluation. Precision gates and singularity behavior are covered by `FixedPointMathTest`.

## Common Examples

### Raw Interop

Use raw values for serialization, network state, or generated tables. `from_raw_unchecked` restores the exact raw value and does not validate domain meaning.

```cpp
using q16 = fixedpoint::fixed_t<16>;

constexpr q16 speed = fixedpoint::FromFloat<16>(3.5);
constexpr std::int32_t raw = speed.raw_value();
constexpr q16 restored = q16::from_raw_unchecked(raw);

static_assert(restored == speed);
```

### Cross-Fracbits Arithmetic

Mixed fixed-point operators use the result-type rules documented above. Use `fixed_cast` when the caller needs a specific output format.

```cpp
using q10 = fixedpoint::fixed_t<10>;
using q16 = fixedpoint::fixed_t<16>;

constexpr q16 a = fixedpoint::FromFloat<16>(1.5);
constexpr q10 b = fixedpoint::FromFloat<10>(0.25);

auto sum = a + b;                         // fixed_t<10>
auto diff = a - b;                        // fixed_t<10>
auto product = a * b;                     // fixed_t<10>
auto quotient = a / b;                    // fixed_t<16>
auto wide = fixedpoint::mul_wide(a, b);   // fixed_t<26>

q16 aligned = fixedpoint::fixed_cast<16>(sum);
q16 assigned = b;                         // fixed-to-fixed alignment
assigned += b;
assigned -= b;
assigned *= b;
assigned /= b;

q10 a10 = a;
bool same = a == a10;                     // mixed-fracbits comparison
bool ordered = b < a;
```

### Integer Bridge Operators

Supported integer bridge operators keep the fixed-point operand's fracbits. Integer construction, integer add/subtract/multiply bridges, and integer/fixed numerator scaling use the integer operand's low 32 bits; fixed/integer division uses the denominator value directly, and comparisons check the full integer range.

```cpp
using fixedpoint::fixed_t;

fixed_t<16> value = fixedpoint::FromFloat<16>(10.5);

value += std::int32_t(2);
value -= std::uint32_t(1);
value *= std::int64_t(3);
value /= std::uint64_t(2);

auto add = value + std::int32_t(1);              // fixed_t<16>
auto sub = std::uint32_t(20) - value;            // fixed_t<16>
auto mul = value * std::int64_t(-2);             // fixed_t<16>
auto div = std::uint64_t(3) / fixedpoint::FromFloat<16>(0.5);
bool in_range = value >= std::int32_t(10);
```

### Wrap And Saturation

Add, subtract, negate, multiply, integer construction, and integer add/subtract/multiply scaling wrap to the low 32 bits. Division by zero saturates. Quotient overflow saturates on fixed/fixed and integer/fixed division; fixed/integer division keeps raw integer division semantics.

```cpp
#include <limits>

using q16 = fixedpoint::fixed_t<16>;

constexpr q16 max_raw = q16::from_raw_unchecked(std::numeric_limits<std::int32_t>::max());
constexpr q16 one_raw = q16::from_raw_unchecked(1);
constexpr q16 wrapped = max_raw + one_raw;

static_assert(wrapped.raw_value() == std::numeric_limits<std::int32_t>::min());

constexpr q16 zero = q16::from_raw_unchecked(0);
constexpr q16 pos_sat = fixedpoint::FromFloat<16>(2.0) / zero;
constexpr q16 neg_sat = fixedpoint::FromFloat<16>(-2.0) / zero;

static_assert(pos_sat.raw_value() == std::numeric_limits<std::int32_t>::max());
static_assert(neg_sat.raw_value() == std::numeric_limits<std::int32_t>::min() + 1);
```

### Math Helpers

`Sqrt`, `InvSqrt`, and `DegreesToRadians` keep the input fracbits. `Sin` and `Cos` return `fixed_t<30>`; `Tan` keeps the input fracbits.

```cpp
using q16 = fixedpoint::fixed_t<16>;

constexpr q16 four = fixedpoint::FromFloat<16>(4.0);
constexpr q16 root = fixedpoint::Sqrt(four);
constexpr q16 inv_root = fixedpoint::InvSqrt(four);

auto radians = fixedpoint::FromFloat<16>(0.7853981633974483);
auto s = fixedpoint::Sin(radians);        // fixed_t<30>
auto c = fixedpoint::Cos(radians);        // fixed_t<30>
auto t = fixedpoint::Tan(radians);        // fixed_t<16>

auto degrees = fixedpoint::FromFloat<16>(45.0);
auto rad = fixedpoint::DegreesToRadians(degrees);
auto sd = fixedpoint::SinDegrees(degrees); // fixed_t<30>
auto cd = fixedpoint::CosDegrees(degrees); // fixed_t<30>
auto td = fixedpoint::TanDegrees(degrees); // fixed_t<16>

static_assert(root.raw_value() == fixedpoint::FromFloat<16>(2.0).raw_value());
```

## Build And Test

Configure and build:

```powershell
cmake -S . -B build
cmake --build build
```

To configure only the header-only library target:

```powershell
cmake -S . -B build -DFIXEDPOINT_BUILD_TESTS=OFF -DFIXEDPOINT_BUILD_BENCHMARKS=OFF
cmake --build build
```

Run tests:

```powershell
ctest --test-dir build --output-on-failure
```

For multi-config generators such as Visual Studio, pass a configuration:

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

The test suite includes:

- `FixedPointPublicApiTest`: umbrella-header smoke, public namespace, standard integer support, layout trait, and fixed-point trait checks.
- `FixedPointCoreTest`: arithmetic, conversion, comparison, wrap, and division behavior.
- `FixedPointMathTest`: sqrt, invsqrt, trigonometry, degree helpers, singularities, and precision gates.
- `FixedPointBenchmarkContractTest`: benchmark workload and report schema contract.

See `tests/test-coverage-audit.md` for coverage notes.

## Benchmark

Build and run the benchmark:

```powershell
cmake --build build --target FixedPointBenchmark --config Release
.\build\Release\FixedPointBenchmark.exe
```

The benchmark writes:

- `benchmark_results/FixedPoint/fixedpoint-benchmark-latest.md`
- `benchmark_results/FixedPoint/fixedpoint-benchmark-YYYYMMDD-HHMMSS.md`

Useful quick-run override:

```powershell
.\build\Release\FixedPointBenchmark.exe --runs=1 --iterations=65536 --input-count=1024 --inner-repeats=1
```

Use optimized builds for performance comparisons. Debug or otherwise unoptimized compiler settings can change ratios dramatically. See `benchmarks/benchmark-contract.md` for the workload and report contract.

## LUT Provenance

`include/FixedPoint/FixedPointPrecomputedLutData.h` is generated by `tools/generate_luts.py`.

The generator uses standard-library double-precision math and round-half-away-from-zero integer quantization:

- `kSinLutRawTrig[i] = round(sin(2*pi*i/16384) * 2^28)` for `i in [0, 16384]`.
- `kTanLutRawTrig[i] = round(tan(2*pi*i/16384) * 2^18)` for `i in [0, 16383]`, except the odd quarter-turn singularities `4096` and `12288`, which saturate to `std::numeric_limits<std::int32_t>::max()`.
- `kSqrtLutQ30[i] = round(sqrt(1 + i/256) * 2^30)` for `i in [0, 255]`.
- `kInvSqrtLutQ30[i] = round((1 / sqrt(1 + i/256)) * 2^30)` for `i in [0, 256]`.

Verify the committed table values:

```powershell
python .\tools\generate_luts.py --check .\include\FixedPoint\FixedPointPrecomputedLutData.h
```

Regenerate the header:

```powershell
python .\tools\generate_luts.py --write .\include\FixedPoint\FixedPointPrecomputedLutData.h
```

When Python 3 is available, `FixedPointLutGenerationCheck` is also registered as a CTest test.

## Single Header

The single-header output is generated from `include/FixedPoint/FixedPoint.h`:

```powershell
python .\tools\generate_single_header.py --include-root .\include --entry .\include\FixedPoint\FixedPoint.h --write .\single_include\FixedPoint\FixedPoint.h
```

Verify the committed generated header:

```powershell
python .\tools\generate_single_header.py --include-root .\include --entry .\include\FixedPoint\FixedPoint.h --check .\single_include\FixedPoint\FixedPoint.h
```

When Python 3 is available, `FixedPointSingleHeaderGenerationCheck` is also registered as a CTest test. `FixedPointSingleHeaderTest` compiles against `single_include` only.

## Project Layout

- `include/FixedPoint/FixedPoint.h`: public entry; defines `fixedpoint::fixed_t<FracBits>`, arithmetic, comparisons, casts, LUT-backed math functions, and namespace configuration macros.
- `include/FixedPoint/FixedPointOps.h`: internal arithmetic, comparison, cast, and integer bridge operators.
- `include/FixedPoint/FixedPointLut.h`: internal LUT helpers used by sqrt and trigonometry.
- `include/FixedPoint/FixedPointPrecomputedLutData.h`: internal precomputed sine, tangent, sqrt, and inverse sqrt LUT data.
- `single_include/FixedPoint/FixedPoint.h`: generated single-header distribution.
- `tools/generate_single_header.py`: single-header generator and committed-header verifier.
- `tools/generate_luts.py`: LUT generator and committed-table verifier.
- `tests/`: standalone CTest executables.
- `benchmarks/`: benchmark runner and benchmark contract notes.

## Limitations

- The library currently exposes scalar fixed-point types only.
- Runtime floating-point construction is intentionally not part of the public API.
- The implementation assumes 32-bit raw storage and does not provide arbitrary-width fixed-point types.
- Trigonometric functions use precomputed lookup data and deterministic approximation contracts rather than exact transcendental evaluation.

## License

FixedPoint is licensed under the MIT License. See `LICENSE` for details.
