#pragma once

#include "FixedPoint/FixedPoint.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string_view>

namespace fixedpoint_tests
{
	using namespace fixedpoint;

	inline int FailedChecks = 0;

	inline void Require(const bool Condition, const std::string_view Message)
	{
		if (!Condition)
		{
			++FailedChecks;
			std::cerr << "FAIL: " << Message << '\n';
		}
	}

	template <typename T, typename U>
	inline void RequireEqual(const T& Actual, const U& Expected, const std::string_view Message)
	{
		if (!(Actual == Expected))
		{
			++FailedChecks;
			std::cerr << "FAIL: " << Message << " actual=" << Actual << " expected=" << Expected << '\n';
		}
	}

	inline bool NearDouble(const double Actual, const double Expected, const double Tolerance)
	{
		return std::abs(Actual - Expected) <= Tolerance;
	}

	template <std::int32_t FracBits>
	inline bool NearFixed(const fixedpoint::fixed_t<FracBits> Value, const double Expected, const double Tolerance)
	{
		return NearDouble(static_cast<double>(Value), Expected, Tolerance);
	}

	inline std::int64_t RoundToInt64Runtime(const double Value)
	{
		return Value >= 0.0 ? static_cast<std::int64_t>(Value + 0.5) : static_cast<std::int64_t>(Value - 0.5);
	}

	template <std::int32_t FracBits>
	inline fixedpoint::fixed_t<FracBits> FixedFromDoubleRuntime(const double Value)
	{
		constexpr double Scale = static_cast<double>(1ll << FracBits);
		const std::int64_t Raw = RoundToInt64Runtime(Value * Scale);
		return fixedpoint::fixed_t<FracBits>::from_raw_unchecked(static_cast<std::int32_t>(Raw));
	}

	inline double RelativeError(const double Got, const double Exact)
	{
		const double Den = std::abs(Exact);
		if (Den <= 1.0e-12)
		{
			return 0.0;
		}
		return std::abs(Got - Exact) / Den;
	}

	template <std::int32_t FracBits>
	inline double QuantizationFloorRel(const double Exact)
	{
		const double Den = std::abs(Exact);
		if (Den <= 1.0e-12)
		{
			return 0.0;
		}
		const double Lsb = 1.0 / static_cast<double>(1ll << FracBits);
		return (0.5 * Lsb) / Den;
	}

	template <std::int32_t FracBits>
	inline double AlgoOnlyRelativeError(const double Got, const double Exact)
	{
		const double TotalRel = RelativeError(Got, Exact);
		const double FloorRel = QuantizationFloorRel<FracBits>(Exact);
		return std::max(0.0, TotalRel - FloorRel);
	}
}
