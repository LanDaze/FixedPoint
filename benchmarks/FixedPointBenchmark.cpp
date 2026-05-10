#include "FixedPoint/FixedPoint.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace fixedpoint;

namespace
{
	struct BenchConfig
	{
		std::int32_t InputCount = 4096;
		std::int32_t Iterations = 4 * 1024 * 1024;
		std::int32_t Runs = 10;
		std::int32_t WarmupRuns = 2;
		std::int32_t InnerRepeats = 4;
		std::uint32_t Seed = 0x4D5E6F77u;
		std::filesystem::path OutputDir = std::filesystem::path("benchmark_results") / "FixedPoint";
	};

	struct BenchResult
	{
		double FixedSeconds = 0.0;
		double FloatSeconds = 0.0;
		double DoubleSeconds = 0.0;
		std::int64_t FixedChecksum = 0;
		double FloatChecksum = 0.0;
		double DoubleChecksum = 0.0;
	};

	struct BenchStats
	{
		double FixedMean = 0.0;
		double FixedStdDev = 0.0;
		double FloatMean = 0.0;
		double FloatStdDev = 0.0;
		double DoubleMean = 0.0;
		double DoubleStdDev = 0.0;
	};

	struct FixedOnlyStats
	{
		double Mean = 0.0;
		double StdDev = 0.0;
	};

	struct FixedOnlyRun
	{
		double Seconds = 0.0;
		std::uint64_t Checksum = 0;
	};

	struct IntegerBenchResult
	{
		double FastSeconds = 0.0;
		double WrappedSeconds = 0.0;
		std::int64_t FastChecksum = 0;
		std::int64_t WrappedChecksum = 0;
	};

	struct IntegerBenchStats
	{
		double FastMean = 0.0;
		double FastStdDev = 0.0;
		double WrappedMean = 0.0;
		double WrappedStdDev = 0.0;
	};

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	struct Inputs
	{
		std::vector<fixed_t<AFracBits>> FixedA;
		std::vector<fixed_t<BFracBits>> FixedB;
		std::vector<fixed_t<AFracBits>> FixedNonNegA;
		std::vector<fixed_t<AFracBits>> FixedTanA;
		std::vector<fixed_t<AFracBits>> FixedTanNearA;
		std::vector<fixed_t<AFracBits>> FixedTanDegA;
		std::vector<fixed_t<AFracBits>> FixedTanDegNearA;
		std::vector<float> FloatA;
		std::vector<float> FloatB;
		std::vector<float> FloatNonNegA;
		std::vector<float> FloatTanA;
		std::vector<float> FloatTanNearA;
		std::vector<float> FloatTanDegA;
		std::vector<float> FloatTanDegNearA;
		std::vector<double> DoubleA;
		std::vector<double> DoubleB;
		std::vector<double> DoubleNonNegA;
		std::vector<double> DoubleTanA;
		std::vector<double> DoubleTanNearA;
		std::vector<double> DoubleTanDegA;
		std::vector<double> DoubleTanDegNearA;
	};

	struct RawInputs
	{
		std::vector<std::int32_t> A;
		std::vector<std::int32_t> B;
	};

	struct IntegerBenchInputs
	{
		std::vector<fixed_t<16>> Fixed;
		std::vector<std::int32_t> I32;
		std::vector<std::int32_t> I32InRange;
		std::vector<std::int32_t> I32NonZero;
		std::vector<std::uint32_t> U32;
		std::vector<std::uint32_t> U32NonZero;
		std::vector<std::int64_t> I64;
		std::vector<std::int64_t> I64NonZero;
		std::vector<std::uint64_t> U64;
		std::vector<std::uint64_t> U64NonZero;
	};

	enum class BenchOp : std::uint8_t
	{
		Add,
		Mul,
		Div,
		Eq,
		Ne,
		Lt,
		Le,
		Gt,
		Ge,
		Sqrt,
		InvSqrt,
		Sin,
		Cos,
		Tan,
		TanNear,
		DegToRad,
		SinDeg,
		CosDeg,
		TanDeg,
		TanDegNear,
	};

	enum class IntegerBenchOp : std::uint8_t
	{
		Add,
		Sub,
		Mul,
		Div,
		Eq,
		Ne,
		Lt,
		Le,
		Gt,
		Ge,
	};

	template <BenchOp Op>
	inline constexpr bool IsCompareOp =
		Op == BenchOp::Eq || Op == BenchOp::Ne || Op == BenchOp::Lt ||
		Op == BenchOp::Le || Op == BenchOp::Gt || Op == BenchOp::Ge;

	template <BenchOp Op>
	inline constexpr bool IsUnaryOp =
		Op == BenchOp::Sqrt || Op == BenchOp::InvSqrt || Op == BenchOp::Sin ||
		Op == BenchOp::Cos || Op == BenchOp::Tan || Op == BenchOp::TanNear ||
		Op == BenchOp::DegToRad || Op == BenchOp::SinDeg || Op == BenchOp::CosDeg ||
		Op == BenchOp::TanDeg || Op == BenchOp::TanDegNear;

	double Ratio(const double Numerator, const double Denominator)
	{
		return Denominator > 0.0 ? Numerator / Denominator : 0.0;
	}

	double NowSeconds()
	{
		using Clock = std::chrono::steady_clock;
		return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
	}

	bool IsPowerOfTwo(const std::int32_t Value)
	{
		return Value > 0 && (Value & (Value - 1)) == 0;
	}

	std::int32_t BenchIndex(const std::int32_t Iteration, const std::int32_t Count)
	{
		return IsPowerOfTwo(Count) ? (Iteration & (Count - 1)) : (Iteration % Count);
	}

	bool ParseInt32(const std::string_view Text, std::int32_t& Out)
	{
		if (Text.empty())
		{
			return false;
		}
		std::int64_t Value = 0;
		for (const char Ch : Text)
		{
			if (Ch < '0' || Ch > '9')
			{
				return false;
			}
			Value = Value * 10 + static_cast<std::int64_t>(Ch - '0');
			if (Value > std::numeric_limits<std::int32_t>::max())
			{
				return false;
			}
		}
		Out = static_cast<std::int32_t>(Value);
		return true;
	}

	bool ParseUInt32(const std::string_view Text, std::uint32_t& Out)
	{
		if (Text.empty())
		{
			return false;
		}
		std::uint64_t Value = 0;
		for (const char Ch : Text)
		{
			if (Ch < '0' || Ch > '9')
			{
				return false;
			}
			Value = Value * 10 + static_cast<std::uint64_t>(Ch - '0');
			if (Value > std::numeric_limits<std::uint32_t>::max())
			{
				return false;
			}
		}
		Out = static_cast<std::uint32_t>(Value);
		return true;
	}

	BenchConfig ParseArgs(const int argc, char** argv)
	{
		BenchConfig Config;
		for (int Index = 1; Index < argc; ++Index)
		{
			const std::string Arg = argv[Index];
			const auto Equal = Arg.find('=');
			if (Equal == std::string::npos)
			{
				continue;
			}
			const std::string Key = Arg.substr(0, Equal);
			const std::string Value = Arg.substr(Equal + 1);
			std::int32_t ParsedI32 = 0;
			std::uint32_t ParsedU32 = 0;
			if ((Key == "--input-count" || Key == "InputCount") && ParseInt32(Value, ParsedI32) && ParsedI32 > 0)
			{
				Config.InputCount = ParsedI32;
			}
			else if ((Key == "--iterations" || Key == "Iterations") && ParseInt32(Value, ParsedI32) && ParsedI32 > 0)
			{
				Config.Iterations = ParsedI32;
			}
			else if ((Key == "--runs" || Key == "Runs") && ParseInt32(Value, ParsedI32) && ParsedI32 > 0)
			{
				Config.Runs = ParsedI32;
			}
			else if ((Key == "--warmup-runs" || Key == "WarmupRuns") && ParseInt32(Value, ParsedI32) && ParsedI32 >= 0)
			{
				Config.WarmupRuns = ParsedI32;
			}
			else if ((Key == "--inner-repeats" || Key == "InnerRepeats") && ParseInt32(Value, ParsedI32) && ParsedI32 > 0)
			{
				Config.InnerRepeats = ParsedI32;
			}
			else if ((Key == "--seed" || Key == "Seed" || Key == "FixedPointBenchSeed") && ParseUInt32(Value, ParsedU32))
			{
				Config.Seed = ParsedU32;
			}
			else if (Key == "--output-dir" || Key == "OutputDir")
			{
				Config.OutputDir = Value;
			}
		}
		return Config;
	}

	RawInputs BuildRawInputs(const std::int32_t Count, const std::uint32_t Seed)
	{
		RawInputs Values;
		Values.A.resize(static_cast<size_t>(Count));
		Values.B.resize(static_cast<size_t>(Count));
		std::uint32_t StateA = Seed ^ 0xA341316Cu;
		std::uint32_t StateB = Seed ^ 0xC8013EA4u;
		for (std::int32_t Index = 0; Index < Count; ++Index)
		{
			StateA = StateA * 1664525u + 1013904223u;
			StateB = StateB * 22695477u + 1u;
			Values.A[static_cast<size_t>(Index)] = static_cast<std::int32_t>((StateA >> 8) & 0x1FFFFu) - (1 << 16);
			Values.B[static_cast<size_t>(Index)] = static_cast<std::int32_t>((StateB >> 10) & 0xFFFFu) + 1;
		}
		return Values;
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	Inputs<AFracBits, BFracBits> BuildInputs(const RawInputs& Raw)
	{
		Inputs<AFracBits, BFracBits> Out;
		const size_t Count = Raw.A.size();
		Out.FixedA.resize(Count);
		Out.FixedB.resize(Count);
		Out.FixedNonNegA.resize(Count);
		Out.FixedTanA.resize(Count);
		Out.FixedTanNearA.resize(Count);
		Out.FixedTanDegA.resize(Count);
		Out.FixedTanDegNearA.resize(Count);
		Out.FloatA.resize(Count);
		Out.FloatB.resize(Count);
		Out.FloatNonNegA.resize(Count);
		Out.FloatTanA.resize(Count);
		Out.FloatTanNearA.resize(Count);
		Out.FloatTanDegA.resize(Count);
		Out.FloatTanDegNearA.resize(Count);
		Out.DoubleA.resize(Count);
		Out.DoubleB.resize(Count);
		Out.DoubleNonNegA.resize(Count);
		Out.DoubleTanA.resize(Count);
		Out.DoubleTanNearA.resize(Count);
		Out.DoubleTanDegA.resize(Count);
		Out.DoubleTanDegNearA.resize(Count);

		constexpr double AScale = static_cast<double>(1 << AFracBits);
		constexpr double BScale = static_cast<double>(1 << BFracBits);
		constexpr double Pi = 3.14159265358979323846;
		for (std::int32_t Index = 0; Index < static_cast<std::int32_t>(Count); ++Index)
		{
			const std::int32_t A = Raw.A[static_cast<size_t>(Index)];
			const std::int32_t B = Raw.B[static_cast<size_t>(Index)];
			const std::int32_t AbsA = A >= 0 ? A : -A;
			const double NormalizedA = static_cast<double>(A) / AScale;
			const double RadNormal = NormalizedA * (Pi / 3.0);
			const double DegNormal = RadNormal * (180.0 / Pi);
			const double Delta = 1e-6 + (static_cast<double>(Index & 1023) * 2.4e-6);
			const std::int32_t Side = Index & 3;
			const double HalfPi = Pi * 0.5;
			const double RadNear =
				Side == 0 ? HalfPi - Delta :
				Side == 1 ? HalfPi + Delta :
				Side == 2 ? -HalfPi - Delta :
							-HalfPi + Delta;
			const double DegNear = RadNear * (180.0 / Pi);
			const auto ToRaw = [](const double Value, const double Scale) -> std::int32_t
			{
				const double Scaled = Value * Scale;
				return static_cast<std::int32_t>(Scaled >= 0.0 ? Scaled + 0.5 : Scaled - 0.5);
			};

			Out.FixedA[static_cast<size_t>(Index)] = fixed_t<AFracBits>::from_raw_unchecked(A);
			Out.FixedB[static_cast<size_t>(Index)] = fixed_t<BFracBits>::from_raw_unchecked(B);
			Out.FixedNonNegA[static_cast<size_t>(Index)] = fixed_t<AFracBits>::from_raw_unchecked(AbsA);
			Out.FixedTanA[static_cast<size_t>(Index)] = fixed_t<AFracBits>::from_raw_unchecked(ToRaw(RadNormal, AScale));
			Out.FixedTanNearA[static_cast<size_t>(Index)] = fixed_t<AFracBits>::from_raw_unchecked(ToRaw(RadNear, AScale));
			Out.FixedTanDegA[static_cast<size_t>(Index)] = fixed_t<AFracBits>::from_raw_unchecked(ToRaw(DegNormal, AScale));
			Out.FixedTanDegNearA[static_cast<size_t>(Index)] = fixed_t<AFracBits>::from_raw_unchecked(ToRaw(DegNear, AScale));
			Out.FloatA[static_cast<size_t>(Index)] = static_cast<float>(static_cast<double>(A) / AScale);
			Out.FloatB[static_cast<size_t>(Index)] = static_cast<float>(static_cast<double>(B) / BScale);
			Out.FloatNonNegA[static_cast<size_t>(Index)] = static_cast<float>(static_cast<double>(AbsA) / AScale);
			Out.FloatTanA[static_cast<size_t>(Index)] = static_cast<float>(RadNormal);
			Out.FloatTanNearA[static_cast<size_t>(Index)] = static_cast<float>(RadNear);
			Out.FloatTanDegA[static_cast<size_t>(Index)] = static_cast<float>(DegNormal);
			Out.FloatTanDegNearA[static_cast<size_t>(Index)] = static_cast<float>(DegNear);
			Out.DoubleA[static_cast<size_t>(Index)] = static_cast<double>(A) / AScale;
			Out.DoubleB[static_cast<size_t>(Index)] = static_cast<double>(B) / BScale;
			Out.DoubleNonNegA[static_cast<size_t>(Index)] = static_cast<double>(AbsA) / AScale;
			Out.DoubleTanA[static_cast<size_t>(Index)] = RadNormal;
			Out.DoubleTanNearA[static_cast<size_t>(Index)] = RadNear;
			Out.DoubleTanDegA[static_cast<size_t>(Index)] = DegNormal;
			Out.DoubleTanDegNearA[static_cast<size_t>(Index)] = DegNear;
		}
		return Out;
	}

	template <typename Kernel>
	double RunTimedRepeats(const BenchConfig& Config, Kernel&& Fn)
	{
		for (std::int32_t Warmup = 0; Warmup < Config.WarmupRuns; ++Warmup)
		{
			for (std::int32_t Repeat = 0; Repeat < Config.InnerRepeats; ++Repeat)
			{
				Fn();
			}
		}
		const double Start = NowSeconds();
		for (std::int32_t Repeat = 0; Repeat < Config.InnerRepeats; ++Repeat)
		{
			Fn();
		}
		return (NowSeconds() - Start) / static_cast<double>(Config.InnerRepeats);
	}

	template <typename Body>
	void RunIndexedKernel(const BenchConfig& Config, Body&& Fn)
	{
		if (IsPowerOfTwo(Config.InputCount))
		{
			const std::int32_t Mask = Config.InputCount - 1;
			for (std::int32_t Iter = 0; Iter < Config.Iterations; ++Iter)
			{
				Fn(Iter & Mask);
			}
		}
		else
		{
			for (std::int32_t Iter = 0; Iter < Config.Iterations; ++Iter)
			{
				Fn(Iter % Config.InputCount);
			}
		}
	}

	std::uint64_t MixFixedOnlyBenchValue(const std::uint64_t Sink, const std::uint64_t Value)
	{
		return ((Sink << 7) | (Sink >> 57)) ^ Value ^ 0x9E3779B185EBCA87ull;
	}

	void ConsumeFixedOnlyBenchValue(const std::uint64_t Value, std::uint64_t& Sink)
	{
		Sink = MixFixedOnlyBenchValue(Sink, Value);
	}

	std::uint64_t FinalizeFixedOnlyBenchSink(const std::uint64_t Sink)
	{
		volatile std::uint64_t ObservedSink = Sink;
		return ObservedSink;
	}

	template <typename Kernel>
	FixedOnlyRun RunTimedFixedOnlyBench(const BenchConfig& Config, Kernel&& Fn, std::uint64_t& OptimizationSink)
	{
		std::uint64_t LocalSink = OptimizationSink;
		for (std::int32_t Warmup = 0; Warmup < Config.WarmupRuns; ++Warmup)
		{
			for (std::int32_t Repeat = 0; Repeat < Config.InnerRepeats; ++Repeat)
			{
				LocalSink = MixFixedOnlyBenchValue(LocalSink, Fn());
			}
		}

		std::uint64_t LastMeasuredChecksum = 0;
		std::vector<std::uint64_t> MeasuredChecksums(static_cast<size_t>(Config.InnerRepeats));
		const double Start = NowSeconds();
		for (std::int32_t Repeat = 0; Repeat < Config.InnerRepeats; ++Repeat)
		{
			LastMeasuredChecksum = Fn();
			MeasuredChecksums[static_cast<size_t>(Repeat)] = LastMeasuredChecksum;
		}
		const double Seconds = (NowSeconds() - Start) / static_cast<double>(Config.InnerRepeats);

		for (const std::uint64_t Checksum : MeasuredChecksums)
		{
			LocalSink = MixFixedOnlyBenchValue(LocalSink, Checksum);
		}
		ConsumeFixedOnlyBenchValue(LocalSink, OptimizationSink);
		return {Seconds, LastMeasuredChecksum};
	}

	template <BenchOp Op, std::int32_t AFracBits, std::int32_t BFracBits>
	auto ApplyFixedBinary(const fixed_t<AFracBits> A, const fixed_t<BFracBits> B)
	{
		if constexpr (Op == BenchOp::Add) return A + B;
		else if constexpr (Op == BenchOp::Mul) return A * B;
		else if constexpr (Op == BenchOp::Div) return A / B;
		else if constexpr (Op == BenchOp::Eq) return A == B;
		else if constexpr (Op == BenchOp::Ne) return A != B;
		else if constexpr (Op == BenchOp::Lt) return A < B;
		else if constexpr (Op == BenchOp::Le) return A <= B;
		else if constexpr (Op == BenchOp::Gt) return A > B;
		else return A >= B;
	}

	template <BenchOp Op, std::int32_t AFracBits>
	auto ApplyFixedUnary(const fixed_t<AFracBits> A)
	{
		if constexpr (Op == BenchOp::Sqrt) return Sqrt(A);
		else if constexpr (Op == BenchOp::InvSqrt) return InvSqrt(A);
		else if constexpr (Op == BenchOp::Sin) return Sin(A);
		else if constexpr (Op == BenchOp::Cos) return Cos(A);
		else if constexpr (Op == BenchOp::Tan) return Tan(A);
		else if constexpr (Op == BenchOp::TanNear) return Tan(A);
		else if constexpr (Op == BenchOp::DegToRad) return DegreesToRadians(A);
		else if constexpr (Op == BenchOp::SinDeg) return SinDegrees(A);
		else if constexpr (Op == BenchOp::CosDeg) return CosDegrees(A);
		else return TanDegrees(A);
	}

	template <BenchOp Op, std::int32_t AFracBits, std::int32_t BFracBits>
	using FixedOutputType = std::conditional_t<
		IsUnaryOp<Op>,
		decltype(ApplyFixedUnary<Op, AFracBits>(std::declval<fixed_t<AFracBits>>())),
		decltype(ApplyFixedBinary<Op, AFracBits, BFracBits>(std::declval<fixed_t<AFracBits>>(), std::declval<fixed_t<BFracBits>>()))>;

	template <BenchOp Op>
	auto ApplyFloatBinary(const float A, const float B)
	{
		if constexpr (Op == BenchOp::Add) return A + B;
		else if constexpr (Op == BenchOp::Mul) return A * B;
		else if constexpr (Op == BenchOp::Div) return A / B;
		else if constexpr (Op == BenchOp::Eq) return A == B;
		else if constexpr (Op == BenchOp::Ne) return A != B;
		else if constexpr (Op == BenchOp::Lt) return A < B;
		else if constexpr (Op == BenchOp::Le) return A <= B;
		else if constexpr (Op == BenchOp::Gt) return A > B;
		else return A >= B;
	}

	template <BenchOp Op>
	auto ApplyDoubleBinary(const double A, const double B)
	{
		if constexpr (Op == BenchOp::Add) return A + B;
		else if constexpr (Op == BenchOp::Mul) return A * B;
		else if constexpr (Op == BenchOp::Div) return A / B;
		else if constexpr (Op == BenchOp::Eq) return A == B;
		else if constexpr (Op == BenchOp::Ne) return A != B;
		else if constexpr (Op == BenchOp::Lt) return A < B;
		else if constexpr (Op == BenchOp::Le) return A <= B;
		else if constexpr (Op == BenchOp::Gt) return A > B;
		else return A >= B;
	}

	template <BenchOp Op, std::int32_t AFracBits, std::int32_t BFracBits>
	BenchResult RunBench(const Inputs<AFracBits, BFracBits>& In, const BenchConfig& Config, const std::int32_t RunIndex)
	{
		using TFixedOutput = FixedOutputType<Op, AFracBits, BFracBits>;
		using TFloatOutput = std::conditional_t<IsCompareOp<Op>, bool, float>;
		using TDoubleOutput = std::conditional_t<IsCompareOp<Op>, bool, double>;
		using TFixedStorage = std::conditional_t<std::same_as<TFixedOutput, bool>, std::uint8_t, TFixedOutput>;
		using TFloatStorage = std::conditional_t<std::same_as<TFloatOutput, bool>, std::uint8_t, TFloatOutput>;
		using TDoubleStorage = std::conditional_t<std::same_as<TDoubleOutput, bool>, std::uint8_t, TDoubleOutput>;
		std::vector<TFixedStorage> FixedOut(static_cast<size_t>(Config.InputCount));
		std::vector<TFloatStorage> FloatOut(static_cast<size_t>(Config.InputCount));
		std::vector<TDoubleStorage> DoubleOut(static_cast<size_t>(Config.InputCount));
		constexpr double DegToRad = 3.14159265358979323846 / 180.0;
		const auto* FixedAData = In.FixedA.data();
		const auto* FixedBData = In.FixedB.data();
		const auto* FixedNonNegData = In.FixedNonNegA.data();
		const auto* FixedTanData = In.FixedTanA.data();
		const auto* FixedTanNearData = In.FixedTanNearA.data();
		const auto* FixedTanDegData = In.FixedTanDegA.data();
		const auto* FixedTanDegNearData = In.FixedTanDegNearA.data();
		auto* FixedOutData = FixedOut.data();
		const float* FloatAData = In.FloatA.data();
		const float* FloatBData = In.FloatB.data();
		const float* FloatNonNegData = In.FloatNonNegA.data();
		const float* FloatTanData = In.FloatTanA.data();
		const float* FloatTanNearData = In.FloatTanNearA.data();
		const float* FloatTanDegData = In.FloatTanDegA.data();
		const float* FloatTanDegNearData = In.FloatTanDegNearA.data();
		auto* FloatOutData = FloatOut.data();
		const double* DoubleAData = In.DoubleA.data();
		const double* DoubleBData = In.DoubleB.data();
		const double* DoubleNonNegData = In.DoubleNonNegA.data();
		const double* DoubleTanData = In.DoubleTanA.data();
		const double* DoubleTanNearData = In.DoubleTanNearA.data();
		const double* DoubleTanDegData = In.DoubleTanDegA.data();
		const double* DoubleTanDegNearData = In.DoubleTanDegNearA.data();
		auto* DoubleOutData = DoubleOut.data();

		const auto FixedKernel = [&]()
		{
			RunIndexedKernel(Config, [&](const std::int32_t Index)
			{
				const size_t I = static_cast<size_t>(Index);
				if constexpr (IsUnaryOp<Op>)
				{
					const fixed_t<AFracBits> A =
						(Op == BenchOp::Sqrt || Op == BenchOp::InvSqrt) ? FixedNonNegData[I] :
						((Op == BenchOp::Tan) ? FixedTanData[I] :
						((Op == BenchOp::TanNear) ? FixedTanNearData[I] :
						((Op == BenchOp::TanDegNear) ? FixedTanDegNearData[I] :
						((Op == BenchOp::TanDeg) ? FixedTanDegData[I] : FixedAData[I]))));
					FixedOutData[I] = ApplyFixedUnary<Op>(A);
				}
				else
				{
					FixedOutData[I] = ApplyFixedBinary<Op>(FixedAData[I], FixedBData[I]);
				}
			});
		};
		const auto FloatKernel = [&]()
		{
			RunIndexedKernel(Config, [&](const std::int32_t Index)
			{
				const size_t I = static_cast<size_t>(Index);
				if constexpr (IsUnaryOp<Op>)
				{
					const float A =
						(Op == BenchOp::Sqrt || Op == BenchOp::InvSqrt) ? FloatNonNegData[I] :
						((Op == BenchOp::Tan) ? FloatTanData[I] :
						((Op == BenchOp::TanNear) ? FloatTanNearData[I] :
						((Op == BenchOp::TanDegNear) ? FloatTanDegNearData[I] :
						((Op == BenchOp::TanDeg) ? FloatTanDegData[I] : FloatAData[I]))));
					if constexpr (Op == BenchOp::Sqrt) FloatOutData[I] = std::sqrt(A);
					else if constexpr (Op == BenchOp::InvSqrt) FloatOutData[I] = 1.0f / std::sqrt(A);
					else if constexpr (Op == BenchOp::Sin) FloatOutData[I] = std::sin(A);
					else if constexpr (Op == BenchOp::Cos) FloatOutData[I] = std::cos(A);
					else if constexpr (Op == BenchOp::Tan || Op == BenchOp::TanNear) FloatOutData[I] = std::tan(A);
					else if constexpr (Op == BenchOp::DegToRad) FloatOutData[I] = A * static_cast<float>(DegToRad);
					else if constexpr (Op == BenchOp::SinDeg) FloatOutData[I] = std::sin(A * static_cast<float>(DegToRad));
					else if constexpr (Op == BenchOp::CosDeg) FloatOutData[I] = std::cos(A * static_cast<float>(DegToRad));
					else FloatOutData[I] = std::tan(A * static_cast<float>(DegToRad));
				}
				else
				{
					FloatOutData[I] = ApplyFloatBinary<Op>(FloatAData[I], FloatBData[I]);
				}
			});
		};
		const auto DoubleKernel = [&]()
		{
			RunIndexedKernel(Config, [&](const std::int32_t Index)
			{
				const size_t I = static_cast<size_t>(Index);
				if constexpr (IsUnaryOp<Op>)
				{
					const double A =
						(Op == BenchOp::Sqrt || Op == BenchOp::InvSqrt) ? DoubleNonNegData[I] :
						((Op == BenchOp::Tan) ? DoubleTanData[I] :
						((Op == BenchOp::TanNear) ? DoubleTanNearData[I] :
						((Op == BenchOp::TanDegNear) ? DoubleTanDegNearData[I] :
						((Op == BenchOp::TanDeg) ? DoubleTanDegData[I] : DoubleAData[I]))));
					if constexpr (Op == BenchOp::Sqrt) DoubleOutData[I] = std::sqrt(A);
					else if constexpr (Op == BenchOp::InvSqrt) DoubleOutData[I] = 1.0 / std::sqrt(A);
					else if constexpr (Op == BenchOp::Sin) DoubleOutData[I] = std::sin(A);
					else if constexpr (Op == BenchOp::Cos) DoubleOutData[I] = std::cos(A);
					else if constexpr (Op == BenchOp::Tan || Op == BenchOp::TanNear) DoubleOutData[I] = std::tan(A);
					else if constexpr (Op == BenchOp::DegToRad) DoubleOutData[I] = A * DegToRad;
					else if constexpr (Op == BenchOp::SinDeg) DoubleOutData[I] = std::sin(A * DegToRad);
					else if constexpr (Op == BenchOp::CosDeg) DoubleOutData[I] = std::cos(A * DegToRad);
					else DoubleOutData[I] = std::tan(A * DegToRad);
				}
				else
				{
					DoubleOutData[I] = ApplyDoubleBinary<Op>(DoubleAData[I], DoubleBData[I]);
				}
			});
		};

		BenchResult Result;
		for (std::int32_t Pass = 0; Pass < 3; ++Pass)
		{
			switch ((RunIndex + Pass) % 3)
			{
			case 0:
				Result.FixedSeconds = RunTimedRepeats(Config, FixedKernel);
				break;
			case 1:
				Result.FloatSeconds = RunTimedRepeats(Config, FloatKernel);
				break;
			default:
				Result.DoubleSeconds = RunTimedRepeats(Config, DoubleKernel);
				break;
			}
		}
		for (std::int32_t Index = 0; Index < Config.InputCount; ++Index)
		{
			const size_t I = static_cast<size_t>(Index);
			if constexpr (std::same_as<TFixedOutput, bool>) Result.FixedChecksum += FixedOut[I] ? 1 : 0;
			else Result.FixedChecksum += FixedOut[I].raw_value();
			Result.FloatChecksum += static_cast<double>(FloatOut[I]);
			Result.DoubleChecksum += static_cast<double>(DoubleOut[I]);
		}
		return Result;
	}

	BenchStats StatsFor(const std::vector<BenchResult>& Samples)
	{
		BenchStats Stats;
		for (const BenchResult& Sample : Samples)
		{
			Stats.FixedMean += Sample.FixedSeconds;
			Stats.FloatMean += Sample.FloatSeconds;
			Stats.DoubleMean += Sample.DoubleSeconds;
		}
		const double Count = static_cast<double>(Samples.size());
		Stats.FixedMean /= Count;
		Stats.FloatMean /= Count;
		Stats.DoubleMean /= Count;
		for (const BenchResult& Sample : Samples)
		{
			Stats.FixedStdDev += (Sample.FixedSeconds - Stats.FixedMean) * (Sample.FixedSeconds - Stats.FixedMean);
			Stats.FloatStdDev += (Sample.FloatSeconds - Stats.FloatMean) * (Sample.FloatSeconds - Stats.FloatMean);
			Stats.DoubleStdDev += (Sample.DoubleSeconds - Stats.DoubleMean) * (Sample.DoubleSeconds - Stats.DoubleMean);
		}
		Stats.FixedStdDev = std::sqrt(Stats.FixedStdDev / Count);
		Stats.FloatStdDev = std::sqrt(Stats.FloatStdDev / Count);
		Stats.DoubleStdDev = std::sqrt(Stats.DoubleStdDev / Count);
		return Stats;
	}

	FixedOnlyStats FixedOnlyStatsFor(const std::vector<double>& Samples)
	{
		FixedOnlyStats Stats;
		for (const double Sample : Samples)
		{
			Stats.Mean += Sample;
		}
		const double Count = static_cast<double>(Samples.size());
		Stats.Mean /= Count;
		for (const double Sample : Samples)
		{
			Stats.StdDev += (Sample - Stats.Mean) * (Sample - Stats.Mean);
		}
		Stats.StdDev = std::sqrt(Stats.StdDev / Count);
		return Stats;
	}

	template <typename Runner>
	std::vector<BenchResult> RunSamples(const BenchConfig& Config, Runner&& Fn, std::int64_t& FixedChecksum, double& FloatChecksum, double& DoubleChecksum)
	{
		std::vector<BenchResult> Samples;
		Samples.reserve(static_cast<size_t>(Config.Runs));
		for (std::int32_t Run = 0; Run < Config.Runs; ++Run)
		{
			BenchResult Sample = Fn(Run);
			FixedChecksum += Sample.FixedChecksum;
			FloatChecksum += Sample.FloatChecksum;
			DoubleChecksum += Sample.DoubleChecksum;
			Samples.push_back(Sample);
		}
		return Samples;
	}

	template <typename IntType>
	void FillIntegerValues(
		std::vector<IntType>& Values,
		std::vector<IntType>& NonZeroValues,
		const RawInputs& Raw)
	{
		const size_t Count = Raw.A.size();
		Values.resize(Count);
		NonZeroValues.resize(Count);
		for (std::int32_t Index = 0; Index < static_cast<std::int32_t>(Count); ++Index)
		{
			IntType Value{};
			if constexpr (std::same_as<IntType, std::int32_t>)
			{
				Value = (Index & 15) == 0 ? std::numeric_limits<std::int32_t>::min() + Index :
					((Index & 15) == 1 ? std::numeric_limits<std::int32_t>::max() - Index : Raw.A[static_cast<size_t>(Index)]);
			}
			else if constexpr (std::same_as<IntType, std::uint32_t>)
			{
				Value = (Index & 15) == 0 ? std::numeric_limits<std::uint32_t>::max() - static_cast<std::uint32_t>(Index) :
					static_cast<std::uint32_t>(Raw.B[static_cast<size_t>(Index)] >= 0 ? Raw.B[static_cast<size_t>(Index)] : -Raw.B[static_cast<size_t>(Index)]);
			}
			else if constexpr (std::same_as<IntType, std::int64_t>)
			{
				Value = (Index & 15) == 0 ? ((1ll << 40) + static_cast<std::int64_t>(Index)) :
					((Index & 15) == 1 ? (-(1ll << 40) + static_cast<std::int64_t>(Index)) : static_cast<std::int64_t>(Raw.A[static_cast<size_t>(Index)]));
			}
			else
			{
				Value = (Index & 15) == 0 ? ((1ull << 48) + static_cast<std::uint64_t>(Index)) :
					((Index & 15) == 1 ? (std::numeric_limits<std::uint64_t>::max() - static_cast<std::uint64_t>(Index)) :
					static_cast<std::uint64_t>(Raw.B[static_cast<size_t>(Index)] >= 0 ? Raw.B[static_cast<size_t>(Index)] : -Raw.B[static_cast<size_t>(Index)]));
			}
			Values[static_cast<size_t>(Index)] = Value;
			NonZeroValues[static_cast<size_t>(Index)] = Value == 0 ? static_cast<IntType>(1) : Value;
		}
	}

	IntegerBenchInputs BuildIntegerInputs(const RawInputs& Raw)
	{
		const size_t Count = Raw.A.size();
		IntegerBenchInputs Inputs;
		Inputs.Fixed.resize(Count);
		Inputs.I32InRange.resize(Count);
		for (std::int32_t Index = 0; Index < static_cast<std::int32_t>(Count); ++Index)
		{
			Inputs.Fixed[static_cast<size_t>(Index)] = fixed_t<16>::from_raw_unchecked(Raw.A[static_cast<size_t>(Index)]);
			Inputs.I32InRange[static_cast<size_t>(Index)] = static_cast<std::int32_t>(static_cast<std::int16_t>(Raw.A[static_cast<size_t>(Index)]));
		}
		FillIntegerValues(Inputs.I32, Inputs.I32NonZero, Raw);
		FillIntegerValues(Inputs.U32, Inputs.U32NonZero, Raw);
		FillIntegerValues(Inputs.I64, Inputs.I64NonZero, Raw);
		FillIntegerValues(Inputs.U64, Inputs.U64NonZero, Raw);
		return Inputs;
	}

	template <typename IntType>
	const std::vector<IntType>& SelectIntegerValues(const IntegerBenchInputs& Inputs, const bool NonZero, const bool InRangeI32 = false)
	{
		if constexpr (std::same_as<IntType, std::int32_t>)
		{
			if (InRangeI32)
			{
				return Inputs.I32InRange;
			}
			return NonZero ? Inputs.I32NonZero : Inputs.I32;
		}
		else if constexpr (std::same_as<IntType, std::uint32_t>)
		{
			return NonZero ? Inputs.U32NonZero : Inputs.U32;
		}
		else if constexpr (std::same_as<IntType, std::int64_t>)
		{
			return NonZero ? Inputs.I64NonZero : Inputs.I64;
		}
		else
		{
			return NonZero ? Inputs.U64NonZero : Inputs.U64;
		}
	}

	template <IntegerBenchOp Op, typename IntType>
	auto ApplyFastInteger(const fixed_t<16> A, const IntType B)
	{
		if constexpr (Op == IntegerBenchOp::Add) return A + B;
		else if constexpr (Op == IntegerBenchOp::Sub) return A - B;
		else if constexpr (Op == IntegerBenchOp::Mul) return A * B;
		else if constexpr (Op == IntegerBenchOp::Div) return A / B;
		else if constexpr (Op == IntegerBenchOp::Eq) return A == B;
		else if constexpr (Op == IntegerBenchOp::Ne) return A != B;
		else if constexpr (Op == IntegerBenchOp::Lt) return A < B;
		else if constexpr (Op == IntegerBenchOp::Le) return A <= B;
		else if constexpr (Op == IntegerBenchOp::Gt) return A > B;
		else return A >= B;
	}

	template <IntegerBenchOp Op, typename IntType>
	auto ApplyWrappedInteger(const fixed_t<16> A, const IntType B)
	{
		const fixed_t<16> Wrapped = fixed_t<16>::from_raw_unchecked(Private::IntegerToScaledRawWrap<16>(B));
		if constexpr (Op == IntegerBenchOp::Add) return A + Wrapped;
		else if constexpr (Op == IntegerBenchOp::Sub) return A - Wrapped;
		else if constexpr (Op == IntegerBenchOp::Mul) return A * Wrapped;
		else if constexpr (Op == IntegerBenchOp::Div) return A / Wrapped;
		else if constexpr (Op == IntegerBenchOp::Eq) return A == Wrapped;
		else if constexpr (Op == IntegerBenchOp::Ne) return A != Wrapped;
		else if constexpr (Op == IntegerBenchOp::Lt) return A < Wrapped;
		else if constexpr (Op == IntegerBenchOp::Le) return A <= Wrapped;
		else if constexpr (Op == IntegerBenchOp::Gt) return A > Wrapped;
		else return A >= Wrapped;
	}

	template <typename TValue>
	std::int64_t IntegerChecksum(const std::vector<TValue>& Values)
	{
		std::int64_t Sum = 0;
		for (const TValue& Value : Values)
		{
			if constexpr (std::same_as<TValue, bool> || std::same_as<TValue, std::uint8_t>)
			{
				Sum += Value ? 1 : 0;
			}
			else
			{
				Sum += Value.raw_value();
			}
		}
		return Sum;
	}

	template <IntegerBenchOp Op, typename IntType>
	IntegerBenchResult RunIntegerBench(const IntegerBenchInputs& Inputs, const BenchConfig& Config, const bool InRangeI32 = false)
	{
		const bool NeedNonZero = Op == IntegerBenchOp::Div;
		const auto& IntValues = SelectIntegerValues<IntType>(Inputs, NeedNonZero, InRangeI32);
		const auto& FixedValues = Inputs.Fixed;
		using OutputType = decltype(ApplyFastInteger<Op>(FixedValues[0], IntValues[0]));
		using StorageType = std::conditional_t<std::same_as<OutputType, bool>, std::uint8_t, OutputType>;
		std::vector<StorageType> FastOut(static_cast<size_t>(Config.InputCount));
		std::vector<StorageType> WrappedOut(static_cast<size_t>(Config.InputCount));
		const auto* FixedData = FixedValues.data();
		const auto* IntData = IntValues.data();
		auto* FastOutData = FastOut.data();
		auto* WrappedOutData = WrappedOut.data();
		const auto FastKernel = [&]()
		{
			RunIndexedKernel(Config, [&](const std::int32_t Index)
			{
				const size_t I = static_cast<size_t>(Index);
				FastOutData[I] = ApplyFastInteger<Op>(FixedData[I], IntData[I]);
			});
		};
		const auto WrappedKernel = [&]()
		{
			RunIndexedKernel(Config, [&](const std::int32_t Index)
			{
				const size_t I = static_cast<size_t>(Index);
				WrappedOutData[I] = ApplyWrappedInteger<Op>(FixedData[I], IntData[I]);
			});
		};
		IntegerBenchResult Result;
		Result.FastSeconds = RunTimedRepeats(Config, FastKernel);
		Result.WrappedSeconds = RunTimedRepeats(Config, WrappedKernel);
		Result.FastChecksum = IntegerChecksum(FastOut);
		Result.WrappedChecksum = IntegerChecksum(WrappedOut);
		return Result;
	}

	IntegerBenchStats StatsForInteger(const std::vector<IntegerBenchResult>& Samples)
	{
		IntegerBenchStats Stats;
		const double Count = static_cast<double>(Samples.size());
		for (const IntegerBenchResult& Sample : Samples)
		{
			Stats.FastMean += Sample.FastSeconds;
			Stats.WrappedMean += Sample.WrappedSeconds;
		}
		Stats.FastMean /= Count;
		Stats.WrappedMean /= Count;
		for (const IntegerBenchResult& Sample : Samples)
		{
			Stats.FastStdDev += (Sample.FastSeconds - Stats.FastMean) * (Sample.FastSeconds - Stats.FastMean);
			Stats.WrappedStdDev += (Sample.WrappedSeconds - Stats.WrappedMean) * (Sample.WrappedSeconds - Stats.WrappedMean);
		}
		Stats.FastStdDev = std::sqrt(Stats.FastStdDev / Count);
		Stats.WrappedStdDev = std::sqrt(Stats.WrappedStdDev / Count);
		return Stats;
	}

	template <IntegerBenchOp Op, typename IntType>
	std::vector<IntegerBenchResult> RunIntegerSamples(const IntegerBenchInputs& Inputs, const BenchConfig& Config, std::int64_t& FastChecksum, std::int64_t& WrappedChecksum, const bool InRangeI32 = false)
	{
		std::vector<IntegerBenchResult> Samples;
		Samples.reserve(static_cast<size_t>(Config.Runs));
		for (std::int32_t Run = 0; Run < Config.Runs; ++Run)
		{
			IntegerBenchResult Sample = RunIntegerBench<Op, IntType>(Inputs, Config, InRangeI32);
			FastChecksum += Sample.FastChecksum;
			WrappedChecksum += Sample.WrappedChecksum;
			Samples.push_back(Sample);
		}
		return Samples;
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	std::vector<double> RunPhaseOnlySamples(const Inputs<AFracBits, BFracBits>& In, const BenchConfig& Config, const bool Degrees, std::uint64_t& OutChecksum)
	{
		const auto* FixedAData = In.FixedA.data();
		const auto Kernel = [&]()
		{
			std::uint64_t Checksum = 0;
			RunIndexedKernel(Config, [&](const std::int32_t Index)
			{
				const size_t I = static_cast<size_t>(Index);
				const std::int32_t Raw = FixedAData[I].raw_value();
				Checksum += Degrees ? Private::ToPhaseFromDegreesRaw<AFracBits>(Raw) : Private::ToPhaseFromFixedRaw<AFracBits>(Raw);
			});
			return Checksum;
		};
		std::uint64_t OptimizationSink = 0;
		std::vector<double> Samples;
		Samples.reserve(static_cast<size_t>(Config.Runs));
		for (std::int32_t Run = 0; Run < Config.Runs; ++Run)
		{
			const FixedOnlyRun Result = RunTimedFixedOnlyBench(Config, Kernel, OptimizationSink);
			Samples.push_back(Result.Seconds);
			OutChecksum += Result.Checksum;
		}
		(void)FinalizeFixedOnlyBenchSink(OptimizationSink);
		return Samples;
	}

	std::string TimestampForFile()
	{
		const auto Now = std::chrono::system_clock::now();
		const std::time_t Time = std::chrono::system_clock::to_time_t(Now);
		std::tm Tm{};
#if defined(_WIN32)
		gmtime_s(&Tm, &Time);
#else
		gmtime_r(&Time, &Tm);
#endif
		std::ostringstream Out;
		Out << std::put_time(&Tm, "%Y%m%d-%H%M%S");
		return Out.str();
	}

	std::string TimestampUtc()
	{
		const auto Now = std::chrono::system_clock::now();
		const std::time_t Time = std::chrono::system_clock::to_time_t(Now);
		std::tm Tm{};
#if defined(_WIN32)
		gmtime_s(&Tm, &Time);
#else
		gmtime_r(&Time, &Tm);
#endif
		std::ostringstream Out;
		Out << std::put_time(&Tm, "%Y-%m-%d %H:%M:%S UTC");
		return Out.str();
	}

	std::string BuildConfigName()
	{
#if defined(FIXEDPOINT_BENCH_BUILD_CONFIG)
		return FIXEDPOINT_BENCH_BUILD_CONFIG;
#else
		return "Unknown";
#endif
	}

	std::string PlatformName()
	{
#if defined(_WIN32)
		return "Windows";
#elif defined(__APPLE__)
		return "macOS";
#elif defined(__linux__)
		return "Linux";
#else
		return "Standalone";
#endif
	}

	std::string Row(const std::string_view Name, const BenchStats& Stats)
	{
		std::ostringstream Out;
		Out << "| " << Name << " | "
			<< std::fixed << std::setprecision(6)
			<< Stats.FixedMean << " | " << Stats.FloatMean << " | " << Stats.DoubleMean << " | "
			<< Stats.FixedStdDev << " | " << Stats.FloatStdDev << " | " << Stats.DoubleStdDev << " | "
			<< std::setprecision(2) << Ratio(Stats.FloatMean, Stats.FixedMean) << "x | "
			<< Ratio(Stats.DoubleMean, Stats.FixedMean) << "x |\n";
		return Out.str();
	}

	std::string PerRunRow(const std::string_view Name, const BenchResult& Sample, const std::int32_t Run)
	{
		std::ostringstream Out;
		Out << "| " << Name << " | " << Run << " | "
			<< std::fixed << std::setprecision(6)
			<< Sample.FixedSeconds << " | " << Sample.FloatSeconds << " | " << Sample.DoubleSeconds << " | "
			<< std::setprecision(2) << Ratio(Sample.FloatSeconds, Sample.FixedSeconds) << "x | "
			<< Ratio(Sample.DoubleSeconds, Sample.FixedSeconds) << "x |\n";
		return Out.str();
	}

	std::string IntegerRow(const std::string_view Name, const IntegerBenchStats& Stats)
	{
		std::ostringstream Out;
		Out << "| " << Name << " | "
			<< std::fixed << std::setprecision(6)
			<< Stats.FastMean << " | " << Stats.WrappedMean << " | "
			<< Stats.FastStdDev << " | " << Stats.WrappedStdDev << " | "
			<< std::setprecision(2) << Ratio(Stats.WrappedMean, Stats.FastMean) << "x |\n";
		return Out.str();
	}

	std::string IntegerPerRunRow(const std::string_view Name, const IntegerBenchResult& Sample, const std::int32_t Run)
	{
		std::ostringstream Out;
		Out << "| " << Name << " | " << Run << " | "
			<< std::fixed << std::setprecision(6)
			<< Sample.FastSeconds << " | " << Sample.WrappedSeconds << " | "
			<< std::setprecision(2) << Ratio(Sample.WrappedSeconds, Sample.FastSeconds) << "x |\n";
		return Out.str();
	}

	void AppendSection(std::ostringstream& Doc, const std::string_view Title, const std::vector<std::pair<std::string_view, BenchStats>>& Rows)
	{
		Doc << "## " << Title << "\n\n";
		Doc << "| Operation | fixed mean(s) | float mean(s) | double mean(s) | fixed stddev(s) | float stddev(s) | double stddev(s) | float/fixed | double/fixed |\n";
		Doc << "|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
		for (const auto& [Name, Stats] : Rows)
		{
			Doc << Row(Name, Stats);
		}
		Doc << "\n";
	}
}

int main(const int argc, char** argv)
{
	const BenchConfig Config = ParseArgs(argc, argv);
	const auto Raw = BuildRawInputs(Config.InputCount, Config.Seed);
	const auto SameInputs = BuildInputs<16, 16>(Raw);
	const auto MixedAddMulInputs = BuildInputs<24, 16>(Raw);
	const auto MixedDivInputs = BuildInputs<16, 10>(Raw);
	const auto IntegerInputs = BuildIntegerInputs(Raw);
	std::int64_t FixedChecksum = 0;
	double FloatChecksum = 0.0;
	double DoubleChecksum = 0.0;
	std::int64_t IntegerFastChecksum = 0;
	std::int64_t IntegerWrappedChecksum = 0;
	std::uint64_t PhaseChecksum = 0;

	const auto RunSame = [&]<BenchOp Op>()
	{
		return RunSamples(Config, [&](const std::int32_t RunIndex) { return RunBench<Op>(SameInputs, Config, RunIndex); }, FixedChecksum, FloatChecksum, DoubleChecksum);
	};
	const auto RunMixed = [&]<BenchOp Op>()
	{
		return RunSamples(Config, [&](const std::int32_t RunIndex) { return RunBench<Op>(MixedAddMulInputs, Config, RunIndex); }, FixedChecksum, FloatChecksum, DoubleChecksum);
	};
	const auto RunMixedDiv = [&]()
	{
		return RunSamples(Config, [&](const std::int32_t RunIndex) { return RunBench<BenchOp::Div>(MixedDivInputs, Config, RunIndex); }, FixedChecksum, FloatChecksum, DoubleChecksum);
	};

	const auto AddSame = RunSame.template operator()<BenchOp::Add>();
	const auto MulSame = RunSame.template operator()<BenchOp::Mul>();
	const auto DivSame = RunSame.template operator()<BenchOp::Div>();
	const auto EqSame = RunSame.template operator()<BenchOp::Eq>();
	const auto NeSame = RunSame.template operator()<BenchOp::Ne>();
	const auto LtSame = RunSame.template operator()<BenchOp::Lt>();
	const auto LeSame = RunSame.template operator()<BenchOp::Le>();
	const auto GtSame = RunSame.template operator()<BenchOp::Gt>();
	const auto GeSame = RunSame.template operator()<BenchOp::Ge>();
	const auto AddMixed = RunMixed.template operator()<BenchOp::Add>();
	const auto MulMixed = RunMixed.template operator()<BenchOp::Mul>();
	const auto DivMixed = RunMixedDiv();
	const auto EqMixed = RunMixed.template operator()<BenchOp::Eq>();
	const auto NeMixed = RunMixed.template operator()<BenchOp::Ne>();
	const auto LtMixed = RunMixed.template operator()<BenchOp::Lt>();
	const auto LeMixed = RunMixed.template operator()<BenchOp::Le>();
	const auto GtMixed = RunMixed.template operator()<BenchOp::Gt>();
	const auto GeMixed = RunMixed.template operator()<BenchOp::Ge>();
	const auto SqrtSamples = RunSame.template operator()<BenchOp::Sqrt>();
	const auto InvSqrtSamples = RunSame.template operator()<BenchOp::InvSqrt>();
	const auto SinSamples = RunSame.template operator()<BenchOp::Sin>();
	const auto CosSamples = RunSame.template operator()<BenchOp::Cos>();
	const auto TanSamples = RunSame.template operator()<BenchOp::Tan>();
	const auto TanNearSamples = RunSame.template operator()<BenchOp::TanNear>();
	const auto DegToRadSamples = RunSame.template operator()<BenchOp::DegToRad>();
	const auto SinDegSamples = RunSame.template operator()<BenchOp::SinDeg>();
	const auto CosDegSamples = RunSame.template operator()<BenchOp::CosDeg>();
	const auto TanDegSamples = RunSame.template operator()<BenchOp::TanDeg>();
	const auto TanDegNearSamples = RunSame.template operator()<BenchOp::TanDegNear>();
	const auto IntAddI32 = RunIntegerSamples<IntegerBenchOp::Add, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntAddU32 = RunIntegerSamples<IntegerBenchOp::Add, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntAddI64 = RunIntegerSamples<IntegerBenchOp::Add, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntAddU64 = RunIntegerSamples<IntegerBenchOp::Add, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntSubI32 = RunIntegerSamples<IntegerBenchOp::Sub, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntSubU32 = RunIntegerSamples<IntegerBenchOp::Sub, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntSubI64 = RunIntegerSamples<IntegerBenchOp::Sub, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntSubU64 = RunIntegerSamples<IntegerBenchOp::Sub, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntMulI32 = RunIntegerSamples<IntegerBenchOp::Mul, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntMulU32 = RunIntegerSamples<IntegerBenchOp::Mul, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntMulI64 = RunIntegerSamples<IntegerBenchOp::Mul, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntMulU64 = RunIntegerSamples<IntegerBenchOp::Mul, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntDivI32 = RunIntegerSamples<IntegerBenchOp::Div, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntDivU32 = RunIntegerSamples<IntegerBenchOp::Div, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntDivI64 = RunIntegerSamples<IntegerBenchOp::Div, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntDivU64 = RunIntegerSamples<IntegerBenchOp::Div, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntEqI32 = RunIntegerSamples<IntegerBenchOp::Eq, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntEqU32 = RunIntegerSamples<IntegerBenchOp::Eq, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntEqI64 = RunIntegerSamples<IntegerBenchOp::Eq, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntEqU64 = RunIntegerSamples<IntegerBenchOp::Eq, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntNeI32 = RunIntegerSamples<IntegerBenchOp::Ne, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntNeU32 = RunIntegerSamples<IntegerBenchOp::Ne, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntNeI64 = RunIntegerSamples<IntegerBenchOp::Ne, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntNeU64 = RunIntegerSamples<IntegerBenchOp::Ne, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntLtI32 = RunIntegerSamples<IntegerBenchOp::Lt, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntLtU32 = RunIntegerSamples<IntegerBenchOp::Lt, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntLtI64 = RunIntegerSamples<IntegerBenchOp::Lt, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntLtU64 = RunIntegerSamples<IntegerBenchOp::Lt, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntLeI32 = RunIntegerSamples<IntegerBenchOp::Le, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntLeU32 = RunIntegerSamples<IntegerBenchOp::Le, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntLeI64 = RunIntegerSamples<IntegerBenchOp::Le, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntLeU64 = RunIntegerSamples<IntegerBenchOp::Le, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntGtI32 = RunIntegerSamples<IntegerBenchOp::Gt, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntGtU32 = RunIntegerSamples<IntegerBenchOp::Gt, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntGtI64 = RunIntegerSamples<IntegerBenchOp::Gt, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntGtU64 = RunIntegerSamples<IntegerBenchOp::Gt, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntGeI32 = RunIntegerSamples<IntegerBenchOp::Ge, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntGeU32 = RunIntegerSamples<IntegerBenchOp::Ge, std::uint32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntGeI64 = RunIntegerSamples<IntegerBenchOp::Ge, std::int64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntGeU64 = RunIntegerSamples<IntegerBenchOp::Ge, std::uint64_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum);
	const auto IntEqI32InRange = RunIntegerSamples<IntegerBenchOp::Eq, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum, true);
	const auto IntNeI32InRange = RunIntegerSamples<IntegerBenchOp::Ne, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum, true);
	const auto IntLtI32InRange = RunIntegerSamples<IntegerBenchOp::Lt, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum, true);
	const auto IntLeI32InRange = RunIntegerSamples<IntegerBenchOp::Le, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum, true);
	const auto IntGtI32InRange = RunIntegerSamples<IntegerBenchOp::Gt, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum, true);
	const auto IntGeI32InRange = RunIntegerSamples<IntegerBenchOp::Ge, std::int32_t>(IntegerInputs, Config, IntegerFastChecksum, IntegerWrappedChecksum, true);

	std::uint64_t RadPhaseChecksum = 0;
	std::uint64_t DegPhaseChecksum = 0;
	const std::vector<double> DegPhaseSeconds = RunPhaseOnlySamples(SameInputs, Config, true, DegPhaseChecksum);
	const std::vector<double> RadPhaseSeconds = RunPhaseOnlySamples(SameInputs, Config, false, RadPhaseChecksum);
	PhaseChecksum += RadPhaseChecksum + DegPhaseChecksum;

	const BenchStats AddSameStats = StatsFor(AddSame);
	const BenchStats MulSameStats = StatsFor(MulSame);
	const BenchStats DivSameStats = StatsFor(DivSame);
	const BenchStats EqSameStats = StatsFor(EqSame);
	const BenchStats NeSameStats = StatsFor(NeSame);
	const BenchStats LtSameStats = StatsFor(LtSame);
	const BenchStats LeSameStats = StatsFor(LeSame);
	const BenchStats GtSameStats = StatsFor(GtSame);
	const BenchStats GeSameStats = StatsFor(GeSame);
	const BenchStats AddMixedStats = StatsFor(AddMixed);
	const BenchStats MulMixedStats = StatsFor(MulMixed);
	const BenchStats DivMixedStats = StatsFor(DivMixed);
	const BenchStats EqMixedStats = StatsFor(EqMixed);
	const BenchStats NeMixedStats = StatsFor(NeMixed);
	const BenchStats LtMixedStats = StatsFor(LtMixed);
	const BenchStats LeMixedStats = StatsFor(LeMixed);
	const BenchStats GtMixedStats = StatsFor(GtMixed);
	const BenchStats GeMixedStats = StatsFor(GeMixed);
	const BenchStats SqrtStats = StatsFor(SqrtSamples);
	const BenchStats InvSqrtStats = StatsFor(InvSqrtSamples);
	const BenchStats SinStats = StatsFor(SinSamples);
	const BenchStats CosStats = StatsFor(CosSamples);
	const BenchStats TanStats = StatsFor(TanSamples);
	const BenchStats TanNearStats = StatsFor(TanNearSamples);
	const BenchStats DegToRadStats = StatsFor(DegToRadSamples);
	const BenchStats SinDegStats = StatsFor(SinDegSamples);
	const BenchStats CosDegStats = StatsFor(CosDegSamples);
	const BenchStats TanDegStats = StatsFor(TanDegSamples);
	const BenchStats TanDegNearStats = StatsFor(TanDegNearSamples);
	const FixedOnlyStats RadPhaseStats = FixedOnlyStatsFor(RadPhaseSeconds);
	const FixedOnlyStats DegPhaseStats = FixedOnlyStatsFor(DegPhaseSeconds);

	std::ostringstream Doc;
	Doc << "# FixedPoint Benchmark Report\n\n";
	const std::string Timestamp = TimestampUtc();
	Doc << "- generated_at: `" << Timestamp << "`\n";
	Doc << "- project: `FixedPoint`\n";
	Doc << "- build_config: `" << BuildConfigName() << "`\n";
	Doc << "- platform: `" << PlatformName() << "`\n";
	Doc << "- benchmark_contract: `fixedpoint-default-v1`\n\n";
	Doc << "Generated by FixedPointBenchmark at `" << Timestamp << "`.\n\n";
	Doc << "## Raw Settings\n\n";
	Doc << "- seed: `" << Config.Seed << "`\n";
	Doc << "- runs: `" << Config.Runs << "`\n";
	Doc << "- iterations: `" << Config.Iterations << "`\n";
	Doc << "- warmup_runs: `" << Config.WarmupRuns << "`\n";
	Doc << "- inner_repeats: `" << Config.InnerRepeats << "`\n";
	Doc << "- same_frac: `Q16,Q16`\n";
	Doc << "- mixed_add_mul: `Q24,Q16`\n";
	Doc << "- mixed_div: `Q16,Q10`\n\n";
	AppendSection(Doc, "Binary Results (Same FracBits)", {{"add", AddSameStats}, {"mul", MulSameStats}, {"div", DivSameStats}});
	AppendSection(Doc, "Binary Results (Mixed FracBits)", {{"add (Q24,Q16)", AddMixedStats}, {"mul (Q24,Q16)", MulMixedStats}, {"div (Q16,Q10)", DivMixedStats}});
	AppendSection(Doc, "Unary/Trig Results", {
		{"sqrt", SqrtStats}, {"invsqrt", InvSqrtStats}, {"sin", SinStats}, {"cos", CosStats}, {"tan", TanStats}, {"tan_near", TanNearStats},
		{"deg2rad", DegToRadStats}, {"sin_deg", SinDegStats}, {"cos_deg", CosDegStats}, {"tan_deg", TanDegStats}, {"tan_deg_near", TanDegNearStats}});
	Doc << "## Fixed-Only Reference\n\n";
	Doc << "| domain | phase_only_q16 mean(s) | phase_only_q16 stddev(s) | /sin | /cos | /sin_deg | /cos_deg |\n";
	Doc << "|---|---:|---:|---:|---:|---:|---:|\n";
	Doc << "| rad | " << std::fixed << std::setprecision(6) << RadPhaseStats.Mean << " | " << RadPhaseStats.StdDev << " | "
		<< std::setprecision(3) << Ratio(RadPhaseStats.Mean, SinStats.FixedMean) << " | " << Ratio(RadPhaseStats.Mean, CosStats.FixedMean)
		<< " | " << Ratio(RadPhaseStats.Mean, SinDegStats.FixedMean) << " | " << Ratio(RadPhaseStats.Mean, CosDegStats.FixedMean) << " |\n";
	Doc << "| deg | " << std::fixed << std::setprecision(6) << DegPhaseStats.Mean << " | " << DegPhaseStats.StdDev << " | "
		<< std::setprecision(3) << Ratio(DegPhaseStats.Mean, SinStats.FixedMean) << " | " << Ratio(DegPhaseStats.Mean, CosStats.FixedMean)
		<< " | " << Ratio(DegPhaseStats.Mean, SinDegStats.FixedMean) << " | " << Ratio(DegPhaseStats.Mean, CosDegStats.FixedMean) << " |\n\n";
	AppendSection(Doc, "Compare Results (Same FracBits)", {{"eq", EqSameStats}, {"ne", NeSameStats}, {"lt", LtSameStats}, {"le", LeSameStats}, {"gt", GtSameStats}, {"ge", GeSameStats}});
	AppendSection(Doc, "Compare Results (Mixed FracBits)", {{"eq", EqMixedStats}, {"ne", NeMixedStats}, {"lt", LtMixedStats}, {"le", LeMixedStats}, {"gt", GtMixedStats}, {"ge", GeMixedStats}});
	Doc << "## Integer Arithmetic Results\n\n";
	Doc << "| Operation | fast mean(s) | wrapped mean(s) | fast stddev(s) | wrapped stddev(s) | wrapped/fast |\n";
	Doc << "|---|---:|---:|---:|---:|---:|\n";
	Doc << IntegerRow("add_i32", StatsForInteger(IntAddI32));
	Doc << IntegerRow("add_u32", StatsForInteger(IntAddU32));
	Doc << IntegerRow("add_i64", StatsForInteger(IntAddI64));
	Doc << IntegerRow("add_u64", StatsForInteger(IntAddU64));
	Doc << IntegerRow("sub_i32", StatsForInteger(IntSubI32));
	Doc << IntegerRow("sub_u32", StatsForInteger(IntSubU32));
	Doc << IntegerRow("sub_i64", StatsForInteger(IntSubI64));
	Doc << IntegerRow("sub_u64", StatsForInteger(IntSubU64));
	Doc << IntegerRow("mul_i32", StatsForInteger(IntMulI32));
	Doc << IntegerRow("mul_u32", StatsForInteger(IntMulU32));
	Doc << IntegerRow("mul_i64", StatsForInteger(IntMulI64));
	Doc << IntegerRow("mul_u64", StatsForInteger(IntMulU64));
	Doc << IntegerRow("div_i32", StatsForInteger(IntDivI32));
	Doc << IntegerRow("div_u32", StatsForInteger(IntDivU32));
	Doc << IntegerRow("div_i64", StatsForInteger(IntDivI64));
	Doc << IntegerRow("div_u64", StatsForInteger(IntDivU64));
	Doc << "\n## Integer Compare Results\n\n";
	Doc << "| Operation | fast mean(s) | wrapped mean(s) | fast stddev(s) | wrapped stddev(s) | wrapped/fast |\n";
	Doc << "|---|---:|---:|---:|---:|---:|\n";
	Doc << IntegerRow("eq_i32", StatsForInteger(IntEqI32));
	Doc << IntegerRow("eq_u32", StatsForInteger(IntEqU32));
	Doc << IntegerRow("eq_i64", StatsForInteger(IntEqI64));
	Doc << IntegerRow("eq_u64", StatsForInteger(IntEqU64));
	Doc << IntegerRow("ne_i32", StatsForInteger(IntNeI32));
	Doc << IntegerRow("ne_u32", StatsForInteger(IntNeU32));
	Doc << IntegerRow("ne_i64", StatsForInteger(IntNeI64));
	Doc << IntegerRow("ne_u64", StatsForInteger(IntNeU64));
	Doc << IntegerRow("lt_i32", StatsForInteger(IntLtI32));
	Doc << IntegerRow("lt_u32", StatsForInteger(IntLtU32));
	Doc << IntegerRow("lt_i64", StatsForInteger(IntLtI64));
	Doc << IntegerRow("lt_u64", StatsForInteger(IntLtU64));
	Doc << IntegerRow("le_i32", StatsForInteger(IntLeI32));
	Doc << IntegerRow("le_u32", StatsForInteger(IntLeU32));
	Doc << IntegerRow("le_i64", StatsForInteger(IntLeI64));
	Doc << IntegerRow("le_u64", StatsForInteger(IntLeU64));
	Doc << IntegerRow("gt_i32", StatsForInteger(IntGtI32));
	Doc << IntegerRow("gt_u32", StatsForInteger(IntGtU32));
	Doc << IntegerRow("gt_i64", StatsForInteger(IntGtI64));
	Doc << IntegerRow("gt_u64", StatsForInteger(IntGtU64));
	Doc << IntegerRow("ge_i32", StatsForInteger(IntGeI32));
	Doc << IntegerRow("ge_u32", StatsForInteger(IntGeU32));
	Doc << IntegerRow("ge_i64", StatsForInteger(IntGeI64));
	Doc << IntegerRow("ge_u64", StatsForInteger(IntGeU64));
	Doc << "\n## Integer Compare In-Range I32 Results\n\n";
	Doc << "| Operation | fast mean(s) | wrapped mean(s) | fast stddev(s) | wrapped stddev(s) | wrapped/fast |\n";
	Doc << "|---|---:|---:|---:|---:|---:|\n";
	Doc << IntegerRow("eq_i32_in_range", StatsForInteger(IntEqI32InRange));
	Doc << IntegerRow("ne_i32_in_range", StatsForInteger(IntNeI32InRange));
	Doc << IntegerRow("lt_i32_in_range", StatsForInteger(IntLtI32InRange));
	Doc << IntegerRow("le_i32_in_range", StatsForInteger(IntLeI32InRange));
	Doc << IntegerRow("gt_i32_in_range", StatsForInteger(IntGtI32InRange));
	Doc << IntegerRow("ge_i32_in_range", StatsForInteger(IntGeI32InRange));
	Doc << "## Per-Run Details\n\n";
	Doc << "| Operation | run | primary mean(s) | secondary mean(s) | tertiary mean(s) | secondary/primary | tertiary/primary |\n";
	Doc << "|---|---:|---:|---:|---:|---:|---:|\n";
	for (std::int32_t Run = 0; Run < Config.Runs; ++Run)
	{
		const size_t I = static_cast<size_t>(Run);
		Doc << PerRunRow("same/add", AddSame[I], Run + 1);
		Doc << PerRunRow("same/mul", MulSame[I], Run + 1);
		Doc << PerRunRow("same/div", DivSame[I], Run + 1);
		Doc << PerRunRow("mixed/add", AddMixed[I], Run + 1);
		Doc << PerRunRow("mixed/mul", MulMixed[I], Run + 1);
		Doc << PerRunRow("mixed/div", DivMixed[I], Run + 1);
		Doc << PerRunRow("sqrt", SqrtSamples[I], Run + 1);
		Doc << PerRunRow("invsqrt", InvSqrtSamples[I], Run + 1);
		Doc << PerRunRow("sin", SinSamples[I], Run + 1);
		Doc << PerRunRow("cos", CosSamples[I], Run + 1);
		Doc << PerRunRow("tan", TanSamples[I], Run + 1);
		Doc << PerRunRow("tan_near", TanNearSamples[I], Run + 1);
		Doc << PerRunRow("deg2rad", DegToRadSamples[I], Run + 1);
		Doc << PerRunRow("sin_deg", SinDegSamples[I], Run + 1);
		Doc << PerRunRow("cos_deg", CosDegSamples[I], Run + 1);
		Doc << PerRunRow("tan_deg", TanDegSamples[I], Run + 1);
		Doc << PerRunRow("tan_deg_near", TanDegNearSamples[I], Run + 1);
		Doc << PerRunRow("same/cmp_eq", EqSame[I], Run + 1);
		Doc << PerRunRow("same/cmp_ne", NeSame[I], Run + 1);
		Doc << PerRunRow("same/cmp_lt", LtSame[I], Run + 1);
		Doc << PerRunRow("same/cmp_le", LeSame[I], Run + 1);
		Doc << PerRunRow("same/cmp_gt", GtSame[I], Run + 1);
		Doc << PerRunRow("same/cmp_ge", GeSame[I], Run + 1);
		Doc << PerRunRow("mixed/cmp_eq", EqMixed[I], Run + 1);
		Doc << PerRunRow("mixed/cmp_ne", NeMixed[I], Run + 1);
		Doc << PerRunRow("mixed/cmp_lt", LtMixed[I], Run + 1);
		Doc << PerRunRow("mixed/cmp_le", LeMixed[I], Run + 1);
		Doc << PerRunRow("mixed/cmp_gt", GtMixed[I], Run + 1);
		Doc << PerRunRow("mixed/cmp_ge", GeMixed[I], Run + 1);
	}
	Doc << "\n| Operation | run | fast mean(s) | wrapped mean(s) | wrapped/fast |\n";
	Doc << "|---|---:|---:|---:|---:|\n";
	for (std::int32_t Run = 0; Run < Config.Runs; ++Run)
	{
		const size_t I = static_cast<size_t>(Run);
		Doc << IntegerPerRunRow("int_arith/add_i32", IntAddI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/add_u32", IntAddU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/add_i64", IntAddI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/add_u64", IntAddU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/sub_i32", IntSubI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/sub_u32", IntSubU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/sub_i64", IntSubI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/sub_u64", IntSubU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/mul_i32", IntMulI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/mul_u32", IntMulU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/mul_i64", IntMulI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/mul_u64", IntMulU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/div_i32", IntDivI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/div_u32", IntDivU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/div_i64", IntDivI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_arith/div_u64", IntDivU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/eq_i32", IntEqI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/eq_u32", IntEqU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/eq_i64", IntEqI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/eq_u64", IntEqU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ne_i32", IntNeI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ne_u32", IntNeU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ne_i64", IntNeI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ne_u64", IntNeU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/lt_i32", IntLtI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/lt_u32", IntLtU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/lt_i64", IntLtI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/lt_u64", IntLtU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/le_i32", IntLeI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/le_u32", IntLeU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/le_i64", IntLeI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/le_u64", IntLeU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/gt_i32", IntGtI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/gt_u32", IntGtU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/gt_i64", IntGtI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/gt_u64", IntGtU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ge_i32", IntGeI32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ge_u32", IntGeU32[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ge_i64", IntGeI64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ge_u64", IntGeU64[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/eq_i32_in_range", IntEqI32InRange[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ne_i32_in_range", IntNeI32InRange[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/lt_i32_in_range", IntLtI32InRange[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/le_i32_in_range", IntLeI32InRange[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/gt_i32_in_range", IntGtI32InRange[I], Run + 1);
		Doc << IntegerPerRunRow("int_cmp/ge_i32_in_range", IntGeI32InRange[I], Run + 1);
	}
	Doc << "\n| Operation | run | fixed mean(s) |\n";
	Doc << "|---|---:|---:|\n";
	for (std::int32_t Run = 0; Run < Config.Runs; ++Run)
	{
		const size_t I = static_cast<size_t>(Run);
		Doc << "| phase/rad | " << (Run + 1) << " | " << std::fixed << std::setprecision(6) << RadPhaseSeconds[I] << " |\n";
		Doc << "| phase/deg | " << (Run + 1) << " | " << std::fixed << std::setprecision(6) << DegPhaseSeconds[I] << " |\n";
	}
	Doc << "\n## Checksums\n\n";
	Doc << "- fixed: `" << FixedChecksum << "`\n";
	Doc << "- float: `" << std::fixed << std::setprecision(6) << FloatChecksum << "`\n";
	Doc << "- double: `" << std::fixed << std::setprecision(6) << DoubleChecksum << "`\n";
	Doc << "- fixed_only_ref_deg_phase: `" << DegPhaseChecksum << "`\n";
	Doc << "- fixed_only_ref_rad_phase: `" << RadPhaseChecksum << "`\n";
	Doc << "- integer_fastpath: `" << IntegerFastChecksum << "`\n";
	Doc << "- integer_wrapped: `" << IntegerWrappedChecksum << "`\n";

	std::filesystem::create_directories(Config.OutputDir);
	const std::filesystem::path Latest = Config.OutputDir / "fixedpoint-benchmark-latest.md";
	const std::filesystem::path Timestamped = Config.OutputDir / ("fixedpoint-benchmark-" + TimestampForFile() + ".md");
	{
		std::ofstream Out(Latest, std::ios::binary);
		Out << Doc.str();
	}
	{
		std::ofstream Out(Timestamped, std::ios::binary);
		Out << Doc.str();
	}
	std::cout << "FixedPoint benchmark reports written:\n"
		<< "  latest: " << Latest.string() << "\n"
		<< "  timestamped: " << Timestamped.string() << "\n";

	if (FixedChecksum == 0 || std::abs(FloatChecksum) <= 1e-12 || std::abs(DoubleChecksum) <= 1e-12 || PhaseChecksum == 0)
	{
		std::cerr << "Benchmark checksum guard failed.\n";
		return 1;
	}
	return 0;
}
