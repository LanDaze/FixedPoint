# FixedPoint

[English](README.md) | 简体中文

FixedPoint 是一个独立的 C++20 header-only 定点数数学库，面向确定性整数域计算。

它适用于需要跨平台、跨编译器保持可复现算术行为的场景，例如模拟、Gameplay、lockstep 逻辑和可 benchmark 的数值内核。核心类型是 `fixedpoint::fixed_t<FracBits>`：使用 signed 32-bit raw storage，并在编译期指定 `[1, 30]` 范围内的小数位数。

## 功能

- C++20 header-only 库。
- 公共 API 默认位于 `fixedpoint` 命名空间。
- `FixedPoint.h` 是唯一对外 include 入口；其他实现头为内部文件。
- 支持为复制集成生成单头文件。
- 基于 signed 32-bit storage 的可配置小数精度。
- 明确的 wrap、saturation 和混精度运算契约。
- 通过 `fixedpoint::FromFloat` 支持编译期浮点常量构造。
- 支持不同 fracbits 定点数之间的运算和比较。
- 支持 `std::int32_t`、`std::uint32_t`、`std::int64_t`、`std::uint64_t` 整数桥接运算。
- 提供 `Sqrt`、`InvSqrt`、`Sin`、`Cos`、`Tan`、`DegreesToRadians`、`SinDegrees`、`CosDegrees`、`TanDegrees`。
- 提供独立 CMake 测试和 benchmark runner。

## 环境要求

- C++20 编译器。
- CMake 3.20 或更高版本，用于构建内置测试和 benchmark。
- 需要二进制补码 signed integer，以及 signed integer 的算术右移；这些假设会通过编译期断言检查。

## 快速开始

将 `include/` 加入编译器 include path，并包含公共头文件：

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

## CMake 集成

直接使用本目录时：

```cmake
add_subdirectory(path/to/FixedPoint)
target_link_libraries(your_target PRIVATE FixedPoint)
```

`FixedPoint` 是 `INTERFACE` target。链接它会为消费方 target 添加 include directory，并要求使用 C++20。

当 FixedPoint 通过 `add_subdirectory()` 被其他项目包含时，测试和 benchmark 默认关闭，避免给父工程增加额外可执行文件。

可用 CMake 选项：

- `FIXEDPOINT_BUILD_TESTS`：构建 CTest 测试程序。仅当 FixedPoint 是顶层 CMake 项目时默认 `ON`。
- `FIXEDPOINT_BUILD_BENCHMARKS`：构建 `FixedPointBenchmark`。仅当 FixedPoint 是顶层 CMake 项目时默认 `ON`。

如果只是复制 header-only 库，推荐先生成单头文件：

```powershell
python .\tools\generate_single_header.py --include-root .\include --entry .\include\FixedPoint\FixedPoint.h --write .\single_include\FixedPoint\FixedPoint.h
```

然后把 `single_include/FixedPoint/FixedPoint.h` 复制到目标项目中，并直接 include 这个复制后的文件。消费方 target 需要以 C++20 编译。

## 命名空间定制

公共 API 默认位于 `fixedpoint` 命名空间。若复制单头文件集成时需要放入项目命名空间，可以修改复制后头文件里的默认命名空间：

```cpp
#ifndef FIXEDPOINT_NAMESPACE
#define FIXEDPOINT_NAMESPACE YourProject::FixedPoint
#endif
```

也可以在 wrapper 头文件里先定义 `FIXEDPOINT_NAMESPACE`，再 include 这个头文件：

```cpp
#pragma once

#define FIXEDPOINT_NAMESPACE YourProjectFixedPoint
#include "ThirdParty/FixedPoint.h"
```

## 核心类型

`fixedpoint::fixed_t<FracBits>` 存储一个 signed 32-bit raw value。

```cpp
using q16 = fixedpoint::fixed_t<16>;

constexpr q16 value = fixedpoint::FromFloat<16>(1.25);
static_assert(value.raw_value() == 81920);
```

`FracBits` 必须在 `[1, 30]` 范围内。scale 为 `1 << FracBits`，因此 Q16 中 `1.0` 的 raw value 是 `65536`。

## 构造与转换

整数构造是 explicit：

```cpp
fixedpoint::fixed_t<16> two(std::int32_t(2));
```

浮点构造函数被有意删除。编译期浮点常量请使用 `FromFloat`：

```cpp
constexpr auto pi = fixedpoint::FromFloat<16>(3.1415926536);
```

核心 API 不提供运行时浮点构造。如果确实需要，请在应用层转换，并显式定义 rounding policy。

通过 explicit cast 转回浮点：

```cpp
double as_double = static_cast<double>(pi);
float as_float = static_cast<float>(pi);
```

使用 `fixedpoint::fixed_cast<ToFracBits>(value)` 在不同定点格式之间对齐。增加 fracbits 时会左移 raw value，并按 32-bit wrap 语义处理；减少 fracbits 时使用算术右移，不做四舍五入。

## 算术契约

库优先保证确定性的整数域行为，而不是在所有地方都做 saturating arithmetic。

- 加法、减法、取负、乘法和整数 scaling 使用明确的 low-32-bit wrap 语义。
- 定点除零时，非负分子 saturate 到 `std::numeric_limits<std::int32_t>::max()`，负分子 saturate 到 `std::numeric_limits<std::int32_t>::min() + 1`。
- 整数除零使用同样的 saturation 规则。
- 整数桥接运算保留定点操作数的 fracbits。

混精度运算有固定的结果类型规则：

| 运算 | 结果类型 | 对齐规则 |
| --- | --- | --- |
| `a + b`, `a - b` | `fixed_t<min(A, B)>` | 两个操作数先对齐到较小 fracbits，再 wrap 加/减。 |
| `a * b` | `fixed_t<min(A, B)>` | 64-bit 乘积下采样到较小 fracbits，再按 low-32-bit wrap 收窄。 |
| `a / b` | `fixed_t<A>` | 除法保留分子 fracbits；分母为零或商溢出时 saturate。 |
| `mul_wide(a, b)` | `fixed_t<clamp(A + B, 1, 30)>` | 比 `operator*` 保留更多小数精度，再按 low-32-bit wrap 收窄。 |
| 比较 | `bool` | raw value 提升到较大 fracbits 的 `std::int64_t` 比较尺度。 |

复合赋值（`+=`、`-=`、`*=`、`/=`）会先执行对应运算，再把结果转换回左值类型。

这些契约由编译期断言和运行时测试覆盖。

## 数学函数

数学辅助函数位于 `FixedPoint.h`。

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

| 函数 | 结果类型 | 契约 |
| --- | --- | --- |
| `Sqrt(x)` | `fixed_t<F>` | `x <= 0` 时返回 `0`；否则使用确定性的整数/LUT 近似。 |
| `InvSqrt(x)` | `fixed_t<F>` | `x <= 0` 时返回 `0`；极小正数可能 saturate 到 `std::numeric_limits<std::int32_t>::max()`。 |
| `Sin(x)`, `Cos(x)` | `fixed_t<30>` | 输入单位为弧度；使用 LUT-backed 确定性近似。 |
| `Tan(x)` | `fixed_t<F>` | 输入单位为弧度；在奇数倍 `pi/2` 附近 saturate，并在奇点两侧保持符号规则。 |
| `DegreesToRadians(x)` | `fixed_t<F>` | 输入单位为角度；确定性定点转换。 |
| `SinDegrees(x)`, `CosDegrees(x)` | `fixed_t<30>` | 输入单位为角度；使用 LUT-backed 确定性近似。 |
| `TanDegrees(x)` | `fixed_t<F>` | 输入单位为角度；在奇数倍 `90` 度附近 saturate，并在奇点两侧保持符号规则。 |

三角函数是确定性近似，不是精确超越函数求值。精度门限和奇点行为由 `FixedPointMathTest` 覆盖。

## 常用示例

### Raw 值互操作

Raw 值适合序列化、网络状态或生成表数据。`from_raw_unchecked` 会恢复完全相同的 raw value，不校验领域语义。

```cpp
using q16 = fixedpoint::fixed_t<16>;

constexpr q16 speed = fixedpoint::FromFloat<16>(3.5);
constexpr std::int32_t raw = speed.raw_value();
constexpr q16 restored = q16::from_raw_unchecked(raw);

static_assert(restored == speed);
```

### 混 fracbits 运算

混精度 fixed-point operator 使用上文记录的结果类型规则。如果调用方需要指定输出格式，使用 `fixed_cast`。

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

### 整数桥接运算

支持的整数桥接 operator 会保留 fixed-point 操作数的 fracbits。整数构造、整数加/减/乘桥接，以及 integer/fixed 的分子 scaling 使用整数操作数的低 32 位；fixed/integer 除法直接使用分母值，比较检查完整整数范围。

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

### Wrap 与 Saturation

加法、减法、取负、乘法、整数构造以及整数加/减/乘 scaling 会 wrap 到低 32 位。除零会 saturate。fixed/fixed 与 integer/fixed 的商溢出会 saturate；fixed/integer 除法保留 raw integer division 语义。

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

### 数学辅助函数

`Sqrt`、`InvSqrt` 和 `DegreesToRadians` 保留输入 fracbits。`Sin` 和 `Cos` 返回 `fixed_t<30>`；`Tan` 保留输入 fracbits。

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

## 构建与测试

配置并构建：

```powershell
cmake -S . -B build
cmake --build build
```

只配置 header-only library target：

```powershell
cmake -S . -B build -DFIXEDPOINT_BUILD_TESTS=OFF -DFIXEDPOINT_BUILD_BENCHMARKS=OFF
cmake --build build
```

运行测试：

```powershell
ctest --test-dir build --output-on-failure
```

Visual Studio 等 multi-config generator 需要指定 configuration：

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

测试套件包括：

- `FixedPointPublicApiTest`：umbrella header、公共命名空间、标准整数支持、layout trait 和 fixed-point trait 检查。
- `FixedPointCustomNamespaceTest`：验证 `FIXEDPOINT_NAMESPACE` 可以把完整 API 放入自定义命名空间。
- `FixedPointSingleHeaderTest`：验证生成的单头文件在没有拆分实现头 include path 的情况下也能编译。
- `FixedPointCoreTest`：算术、转换、比较、wrap 和除法行为。
- `FixedPointMathTest`：sqrt、invsqrt、三角函数、角度辅助函数、奇点和精度门限。
- `FixedPointBenchmarkContractTest`：benchmark workload 和报告 schema 契约。

覆盖说明见 `tests/test-coverage-audit.md`。

## Benchmark

构建并运行 benchmark：

```powershell
cmake --build build --target FixedPointBenchmark --config Release
.\build\Release\FixedPointBenchmark.exe
```

benchmark 输出：

- `benchmark_results/FixedPoint/fixedpoint-benchmark-latest.md`
- `benchmark_results/FixedPoint/fixedpoint-benchmark-YYYYMMDD-HHMMSS.md`

快速运行参数示例：

```powershell
.\build\Release\FixedPointBenchmark.exe --runs=1 --iterations=65536 --input-count=1024 --inner-repeats=1
```

性能对比请使用优化构建。Debug 或未优化编译设置会显著影响结果比例。workload 和报告契约见 `benchmarks/benchmark-contract.md`。

## LUT 来源

`include/FixedPoint/FixedPointPrecomputedLutData.h` 由 `tools/generate_luts.py` 生成。

生成器使用标准库 double-precision math，并采用 round-half-away-from-zero 整数量化：

- `kSinLutRawTrig[i] = round(sin(2*pi*i/16384) * 2^28)`，`i in [0, 16384]`。
- `kTanLutRawTrig[i] = round(tan(2*pi*i/16384) * 2^18)`，`i in [0, 16383]`；奇数 quarter-turn 奇点 `4096` 和 `12288` saturate 到 `std::numeric_limits<std::int32_t>::max()`。
- `kSqrtLutQ30[i] = round(sqrt(1 + i/256) * 2^30)`，`i in [0, 255]`。
- `kInvSqrtLutQ30[i] = round((1 / sqrt(1 + i/256)) * 2^30)`，`i in [0, 256]`。

校验已提交的表数据：

```powershell
python .\tools\generate_luts.py --check .\include\FixedPoint\FixedPointPrecomputedLutData.h
```

重新生成 header：

```powershell
python .\tools\generate_luts.py --write .\include\FixedPoint\FixedPointPrecomputedLutData.h
```

当 Python 3 可用时，`FixedPointLutGenerationCheck` 也会注册为 CTest 测试。

## 单头文件

单头文件由 `include/FixedPoint/FixedPoint.h` 展开生成：

```powershell
python .\tools\generate_single_header.py --include-root .\include --entry .\include\FixedPoint\FixedPoint.h --write .\single_include\FixedPoint\FixedPoint.h
```

校验已提交的生成文件：

```powershell
python .\tools\generate_single_header.py --include-root .\include --entry .\include\FixedPoint\FixedPoint.h --check .\single_include\FixedPoint\FixedPoint.h
```

当 Python 3 可用时，`FixedPointSingleHeaderGenerationCheck` 也会注册为 CTest 测试。

## 项目结构

- `include/FixedPoint/FixedPoint.h`：唯一公共入口；定义 `fixedpoint::fixed_t<FracBits>`、算术、比较、cast、LUT-backed 数学函数和命名空间配置宏。
- `include/FixedPoint/FixedPointOps.h`：内部算术、比较、cast 和整数桥接运算。
- `include/FixedPoint/FixedPointLut.h`：内部 sqrt 和三角函数 LUT helpers。
- `include/FixedPoint/FixedPointPrecomputedLutData.h`：内部预计算 sine、tangent、sqrt 和 inverse sqrt LUT 数据。
- `single_include/FixedPoint/FixedPoint.h`：生成的单头分发文件。
- `tools/generate_single_header.py`：单头文件生成器和已提交单头校验器。
- `tools/generate_luts.py`：LUT 生成器和已提交表数据校验器。
- `tests/`：独立 CTest executable。
- `benchmarks/`：benchmark runner 和 benchmark contract notes。

## 限制

- 当前只暴露标量 fixed-point 类型。
- 公共 API 不包含运行时浮点构造。
- 实现假设 32-bit raw storage，不提供 arbitrary-width fixed-point 类型。
- 三角函数使用预计算查找表和确定性近似契约，而不是精确超越函数求值。

## 许可证

FixedPoint 使用 MIT License。详见 `LICENSE`。
