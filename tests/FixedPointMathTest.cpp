#include "FixedPointTestCommon.h"

#include <algorithm>
#include <bit>
#include <type_traits>

using namespace fixedpoint;
using namespace fixedpoint_tests;

static_assert(Sqrt(FromFloat<16>(4.0)).raw_value() == FromFloat<16>(2.0).raw_value());
static_assert(InvSqrt(FromFloat<16>(4.0)).raw_value() > 0);
static_assert(InvSqrt(fixed_t<30>::from_raw_unchecked(1)).raw_value() == std::numeric_limits<std::int32_t>::max());
static_assert(DegreesToRadians(FromFloat<16>(180.0)).raw_value() > 0);
static_assert(Private::QuantizeRatioMulShift(2398762259ll, (1ll << 37), 37) == 2398762259ll);
static_assert(Private::MulShiftRoundToNearestSignedConst<37, 2398762259ll>(FromFloat<16>(180.0).raw_value()) == DegreesToRadians(FromFloat<16>(180.0)).raw_value());
static_assert(std::is_same_v<decltype(fixed_t<16>{} + fixed_t<10>{}), fixed_t<10>>);
static_assert(std::is_same_v<decltype(fixed_t<16>{} - fixed_t<10>{}), fixed_t<10>>);
static_assert(std::is_same_v<decltype(fixed_t<16>{} * fixed_t<10>{}), fixed_t<10>>);
static_assert(std::is_same_v<decltype(Sin(fixed_t<8>{})), fixed_t<30>>);
static_assert(std::is_same_v<decltype(Cos(fixed_t<16>{})), fixed_t<30>>);
static_assert(std::is_same_v<decltype(SinDegrees(fixed_t<8>{})), fixed_t<30>>);
static_assert(std::is_same_v<decltype(CosDegrees(fixed_t<24>{})), fixed_t<30>>);
static_assert(Private::UnsignedBitsToSigned(static_cast<std::uint32_t>(std::bit_cast<std::uint64_t>(std::int64_t(-1)) << 2)) == -4);

namespace
{
	template <std::int32_t FracBits>
	consteval double SqrtAlgoRelThreshold()
	{
		return 0.01;
	}

	template <std::int32_t FracBits>
	consteval double InvSqrtAlgoRelThreshold()
	{
		return 0.01;
	}

	template <std::int32_t FracBits>
	consteval double TrigAbsTolerance()
	{
		if constexpr (FracBits <= 2)
		{
			return 0.55;
		}
		return 0.02;
	}

	template <std::int32_t FracBits>
	consteval std::int32_t SpecInvInputRaw()
	{
		if constexpr (FracBits <= 28)
		{
			return 4 << FracBits;
		}
		return 1 << FracBits;
	}

	template <std::int32_t FracBits>
	consteval std::int32_t SpecAngleRaw()
	{
		return (9 * (1 << FracBits)) / 10;
	}

	template <std::int32_t FracBits>
	void CheckMathOpsByFracBits(const std::string_view Prefix)
	{
		const auto invInput = fixed_t<FracBits>::from_raw_unchecked(SpecInvInputRaw<FracBits>());
		const auto angle = fixed_t<FracBits>::from_raw_unchecked(SpecAngleRaw<FracBits>());
		const auto invRoot = InvSqrt(invInput);
		const auto sinV = Sin(angle);
		const auto cosV = Cos(angle);
		const double invSqrtExact = 1.0 / std::sqrt(static_cast<double>(invInput));
		const double invSqrtAlgoRel = AlgoOnlyRelativeError<FracBits>(static_cast<double>(invRoot), invSqrtExact);
		constexpr std::int32_t sqrtRawDivisors[] = {256, 128, 64, 32, 16, 8, 4, 2};
		double maxSqrtAlgoRel = 0.0;
		for (const std::int32_t divisor : sqrtRawDivisors)
		{
			const auto pos = fixed_t<FracBits>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max() / divisor);
			const auto root = Sqrt(pos);
			const double sqrtExact = std::sqrt(static_cast<double>(pos));
			maxSqrtAlgoRel = std::max(maxSqrtAlgoRel, AlgoOnlyRelativeError<FracBits>(static_cast<double>(root), sqrtExact));
		}

		Require(maxSqrtAlgoRel <= SqrtAlgoRelThreshold<FracBits>(), std::string(Prefix) + " sqrt algo-relative error budget");
		Require(invSqrtAlgoRel <= InvSqrtAlgoRelThreshold<FracBits>(), std::string(Prefix) + " invsqrt algo-relative error budget");
		Require((std::is_same_v<std::remove_cv_t<decltype(sinV)>, fixed_t<30>>), std::string(Prefix) + " sin return type");
		Require((std::is_same_v<std::remove_cv_t<decltype(cosV)>, fixed_t<30>>), std::string(Prefix) + " cos return type");
		Require(NearFixed(sinV, std::sin(static_cast<double>(angle)), TrigAbsTolerance<FracBits>()), std::string(Prefix) + " sin correctness");
		Require(NearFixed(cosV, std::cos(static_cast<double>(angle)), TrigAbsTolerance<FracBits>()), std::string(Prefix) + " cos correctness");
	}

	template <std::int32_t FracBits>
	void CheckTanSingularityNeighborhood(const std::string_view Prefix, const bool CheckPositiveSide, const bool CheckNegativeSide)
	{
		auto findNeighborsAroundSingularityPhase = [](const fixed_t<FracBits> around, const std::uint32_t singularityPhase, fixed_t<FracBits>& outLeft, fixed_t<FracBits>& outRight, bool& outFoundLeft, bool& outFoundRight)
		{
			const std::int32_t aroundRaw = around.raw_value();
			outFoundLeft = false;
			outFoundRight = false;

			std::int32_t leftRaw = aroundRaw;
			while (leftRaw > std::numeric_limits<std::int32_t>::min())
			{
				--leftRaw;
				if (fixedpoint::Private::ToPhaseFromFixedRaw<FracBits>(leftRaw) < singularityPhase)
				{
					outFoundLeft = true;
					break;
				}
			}

			std::int32_t rightRaw = aroundRaw;
			while (rightRaw < std::numeric_limits<std::int32_t>::max())
			{
				++rightRaw;
				if (fixedpoint::Private::ToPhaseFromFixedRaw<FracBits>(rightRaw) > singularityPhase)
				{
					outFoundRight = true;
					break;
				}
			}

			outLeft = fixed_t<FracBits>::from_raw_unchecked(leftRaw);
			outRight = fixed_t<FracBits>::from_raw_unchecked(rightRaw);
		};

		if (CheckPositiveSide)
		{
			const auto halfPi = FromFloat<FracBits>(1.5707963267948966);
			fixed_t<FracBits> left{};
			fixed_t<FracBits> right{};
			bool foundLeft = false;
			bool foundRight = false;
			findNeighborsAroundSingularityPhase(halfPi, 0x40000000u, left, right, foundLeft, foundRight);
			Require(foundLeft && foundRight, std::string(Prefix) + " +pi/2 has phase-side neighbors");
			if (foundLeft && foundRight)
			{
				const auto tanLeft = Tan(left);
				const auto tanRight = Tan(right);
				if constexpr (FracBits >= 16)
				{
					Require(tanLeft.raw_value() > (std::numeric_limits<std::int32_t>::max() / 2), std::string(Prefix) + " tan +pi/2 left saturates positive");
					Require(tanRight.raw_value() < (std::numeric_limits<std::int32_t>::min() / 2), std::string(Prefix) + " tan +pi/2 right saturates negative");
				}
				else
				{
					Require(tanLeft.raw_value() > 0, std::string(Prefix) + " tan +pi/2 left positive");
					Require(tanRight.raw_value() < 0, std::string(Prefix) + " tan +pi/2 right negative");
				}
			}
		}

		if (CheckNegativeSide)
		{
			const auto negativeHalfPi = FromFloat<FracBits>(-1.5707963267948966);
			fixed_t<FracBits> left{};
			fixed_t<FracBits> right{};
			bool foundLeft = false;
			bool foundRight = false;
			findNeighborsAroundSingularityPhase(negativeHalfPi, 0xc0000000u, left, right, foundLeft, foundRight);
			Require(foundLeft && foundRight, std::string(Prefix) + " -pi/2 has phase-side neighbors");
			if (foundLeft && foundRight)
			{
				const auto tanLeft = Tan(left);
				const auto tanRight = Tan(right);
				if constexpr (FracBits >= 16)
				{
					Require(tanLeft.raw_value() > (std::numeric_limits<std::int32_t>::max() / 2), std::string(Prefix) + " tan -pi/2 left saturates positive");
					Require(tanRight.raw_value() < (std::numeric_limits<std::int32_t>::min() / 2), std::string(Prefix) + " tan -pi/2 right saturates negative");
				}
				else
				{
					Require(tanLeft.raw_value() > 0, std::string(Prefix) + " tan -pi/2 left positive");
					Require(tanRight.raw_value() < 0, std::string(Prefix) + " tan -pi/2 right negative");
				}
			}
		}
	}

	template <std::int32_t FracBits>
	void CheckTanDegreesSingularityNeighborhood(const std::string_view Prefix, const bool CheckPositiveSide, const bool CheckNegativeSide)
	{
		if constexpr (!IsValidFromFloatInput<FracBits>(90.0) || !IsValidFromFloatInput<FracBits>(-90.0))
		{
			return;
		}
		else
		{
			const auto positiveCenter = FromFloat<FracBits>(90.0);
			const auto positiveLeft = fixed_t<FracBits>::from_raw_unchecked(positiveCenter.raw_value() - 1);
			const auto positiveRight = fixed_t<FracBits>::from_raw_unchecked(positiveCenter.raw_value() + 1);
			const auto negativeCenter = FromFloat<FracBits>(-90.0);
			const auto negativeLeft = fixed_t<FracBits>::from_raw_unchecked(negativeCenter.raw_value() - 1);
			const auto negativeRight = fixed_t<FracBits>::from_raw_unchecked(negativeCenter.raw_value() + 1);
			if (CheckPositiveSide)
			{
				Require(TanDegrees(positiveLeft).raw_value() > 0, std::string(Prefix) + " tan_deg +90 left positive");
				Require(TanDegrees(positiveRight).raw_value() < 0, std::string(Prefix) + " tan_deg +90 right negative");
			}
			if (CheckNegativeSide)
			{
				Require(TanDegrees(negativeLeft).raw_value() > 0, std::string(Prefix) + " tan_deg -90 left positive");
				Require(TanDegrees(negativeRight).raw_value() < 0, std::string(Prefix) + " tan_deg -90 right negative");
			}
		}
	}

	template <std::int32_t FracBits>
	void CheckDegreesTrigLargeSampleConsistency(const std::string_view Prefix)
	{
		constexpr std::int32_t samples = 4096;
		constexpr double requestedMaxDegrees = 720.0;
		constexpr double sinCosTol = (FracBits <= 8) ? 0.05 : ((FracBits <= 16) ? 0.01 : 0.003);
		constexpr double tanTol = (FracBits <= 8) ? 0.12 : ((FracBits <= 16) ? 0.03 : 0.008);
		constexpr double skipCosAbs = (FracBits <= 8) ? 0.20 : ((FracBits <= 16) ? 0.10 : 0.05);
		constexpr double maxRepresentableDegrees = static_cast<double>(std::numeric_limits<std::int32_t>::max()) / static_cast<double>(std::int64_t(1) << FracBits);
		constexpr double effectiveMaxDegrees = (maxRepresentableDegrees < requestedMaxDegrees) ? maxRepresentableDegrees : requestedMaxDegrees;
		static_assert(effectiveMaxDegrees > 0.0);

		for (std::int32_t i = 0; i < samples; ++i)
		{
			const double deg = -effectiveMaxDegrees + ((2.0 * effectiveMaxDegrees) * static_cast<double>(i) / static_cast<double>(samples - 1));
			const auto d = FixedFromDoubleRuntime<FracBits>(deg);
			const auto r = DegreesToRadians(d);
			const double sinDeg = static_cast<double>(SinDegrees(d));
			const double cosDeg = static_cast<double>(CosDegrees(d));
			const double tanDeg = static_cast<double>(TanDegrees(d));
			const double sinRad = static_cast<double>(Sin(r));
			const double cosRad = static_cast<double>(Cos(r));
			const double tanRad = static_cast<double>(Tan(r));
			Require(std::abs(sinDeg - sinRad) <= sinCosTol, std::string(Prefix) + " sin_deg vs sin(rad)");
			Require(std::abs(cosDeg - cosRad) <= sinCosTol, std::string(Prefix) + " cos_deg vs cos(rad)");
			if (std::abs(cosRad) >= skipCosAbs)
			{
				Require(std::abs(tanDeg - tanRad) <= tanTol, std::string(Prefix) + " tan_deg vs tan(rad)");
			}
		}
	}
}

int main()
{
	const fixed_t<16> zero16 = FromFloat<16>(0.0);
	const fixed_t<16> one16 = FromFloat<16>(1.0);
	const fixed_t<16> four16 = FromFloat<16>(4.0);
	RequireEqual(Sqrt(zero16).raw_value(), 0, "sqrt(0) should be 0");
	Require(NearFixed(Sqrt(one16), 1.0, 0.0005), "sqrt(1) should be near 1");
	Require(NearFixed(Sqrt(four16), 2.0, 0.0005), "sqrt(4) should be near 2");
	RequireEqual(Sqrt(FromFloat<16>(-9.0)).raw_value(), 0, "sqrt(negative) should return 0");
	RequireEqual(InvSqrt(zero16).raw_value(), 0, "invsqrt(0) should be 0");
	Require(NearFixed(InvSqrt(one16), 1.0, 0.02), "invsqrt(1) should be near 1");
	Require(NearFixed(InvSqrt(four16), 0.5, 0.02), "invsqrt(4) should be near 0.5");
	Require(NearFixed(InvSqrt(FromFloat<16>(0.25)), 2.0, 0.03), "invsqrt(0.25) should be near 2");
	RequireEqual(InvSqrt(FromFloat<16>(-1.0)).raw_value(), 0, "invsqrt(negative) should return 0");
	constexpr fixed_t<30> tinyPositive = fixed_t<30>::from_raw_unchecked(1);
	constexpr std::int32_t expectedTinyInvSqrt = InvSqrt(tinyPositive).raw_value();
	RequireEqual(expectedTinyInvSqrt, std::numeric_limits<std::int32_t>::max(), "constexpr tiny positive invsqrt saturates");
	RequireEqual(InvSqrt(tinyPositive).raw_value(), expectedTinyInvSqrt, "runtime tiny positive invsqrt matches constexpr saturation");

	Require((std::is_same_v<decltype(Sin(FromFloat<8>(0.25))), fixed_t<30>>), "Sin(Q8) returns Q30");
	Require((std::is_same_v<decltype(Cos(FromFloat<16>(0.25))), fixed_t<30>>), "Cos(Q16) returns Q30");
	Require((std::is_same_v<decltype(SinDegrees(FromFloat<8>(30.0))), fixed_t<30>>), "SinDegrees(Q8) returns Q30");
	Require((std::is_same_v<decltype(CosDegrees(FromFloat<24>(30.0))), fixed_t<30>>), "CosDegrees(Q24) returns Q30");

	const fixed_t<16> halfPi = FromFloat<16>(1.5707963267948966);
	const fixed_t<16> pi = FromFloat<16>(3.1415926535897932);
	const fixed_t<16> threeHalfPi = FromFloat<16>(4.7123889803846898);
	Require(NearDouble(static_cast<double>(Sin(zero16)), 0.0, 0.005), "sin(0) ~= 0");
	Require(NearDouble(static_cast<double>(Cos(zero16)), 1.0, 0.005), "cos(0) ~= 1");
	Require(NearDouble(static_cast<double>(Sin(halfPi)), 1.0, 0.008), "sin(pi/2) ~= 1");
	Require(NearDouble(static_cast<double>(Cos(halfPi)), 0.0, 0.008), "cos(pi/2) ~= 0");
	Require(NearDouble(static_cast<double>(Sin(pi)), 0.0, 0.02), "sin(pi) ~= 0");
	Require(NearDouble(static_cast<double>(Cos(pi)), -1.0, 0.02), "cos(pi) ~= -1");
	Require(NearDouble(static_cast<double>(Sin(threeHalfPi)), -1.0, 0.02), "sin(3pi/2) ~= -1");

	for (const std::int32_t raw : {-32, -1, 0, 1, 32})
	{
		const auto q16 = fixed_t<16>::from_raw_unchecked(raw);
		const auto q24 = fixed_t<24>::from_raw_unchecked(raw);
		Require((raw < 0 ? Sin(q16).raw_value() <= 0 : Sin(q16).raw_value() >= 0), "Q16 sin sign around 0 rad");
		Require((raw < 0 ? Sin(q24).raw_value() <= 0 : Sin(q24).raw_value() >= 0), "Q24 sin sign around 0 rad");
		Require(Cos(q16).raw_value() > 0, "Q16 cos stays positive around 0 rad");
		Require(Cos(q24).raw_value() > 0, "Q24 cos stays positive around 0 rad");
	}
	Require(std::abs(Sin(zero16).raw_value()) <= 1, "sin(0) near zero around 0 rad");
	Require(std::abs(SinDegrees(zero16).raw_value()) <= 1, "sin_deg(0) near zero around 0 deg");

	Require(NearFixed(DegreesToRadians(FromFloat<16>(0.0)), 0.0, 0.001), "deg2rad(0) ~= 0");
	Require(NearFixed(DegreesToRadians(FromFloat<16>(90.0)), 1.5707963268, 0.01), "deg2rad(90) ~= pi/2");
	Require(NearFixed(DegreesToRadians(FromFloat<16>(180.0)), 3.1415926536, 0.01), "deg2rad(180) ~= pi");
	Require(NearFixed(DegreesToRadians(FromFloat<16>(-90.0)), -1.5707963268, 0.01), "deg2rad(-90) ~= -pi/2");
	Require(NearFixed(DegreesToRadians(FromFloat<16>(360.0)), 6.2831853072, 0.02), "deg2rad(360) ~= 2pi");
	Require(NearDouble(static_cast<double>(SinDegrees(FromFloat<16>(90.0))), 1.0, 0.01), "sin(90deg) ~= 1");
	Require(NearDouble(static_cast<double>(CosDegrees(FromFloat<16>(180.0))), -1.0, 0.02), "cos(180deg) ~= -1");
	Require(NearFixed(TanDegrees(FromFloat<16>(45.0)), 1.0, 0.03), "tan(45deg) ~= 1");

	for (const double deg : {-45.0, 0.0, 30.0, 60.0, 120.0})
	{
		const auto d = FixedFromDoubleRuntime<16>(deg);
		const double radians = static_cast<double>(d) * 3.14159265358979323846 / 180.0;
		Require(NearDouble(static_cast<double>(SinDegrees(d)), std::sin(radians), 0.015), "Q16 sin(deg) close to exact");
		Require(NearDouble(static_cast<double>(CosDegrees(d)), std::cos(radians), 0.015), "Q16 cos(deg) close to exact");
		Require(NearFixed(TanDegrees(d), std::tan(radians), 0.04), "Q16 tan(deg) close to exact");
	}

	const fixed_t<16> baseDeg = FromFloat<16>(37.0);
	const fixed_t<16> shiftedDeg = baseDeg + FromFloat<16>(360.0);
	const fixed_t<16> baseRad = DegreesToRadians(baseDeg);
	const fixed_t<16> shiftedRad = DegreesToRadians(shiftedDeg);
	Require(NearDouble(static_cast<double>(Sin(baseRad)), static_cast<double>(Sin(shiftedRad)), 0.01), "sin(deg+360) matches sin(deg)");
	Require(NearDouble(static_cast<double>(Cos(baseRad)), static_cast<double>(Cos(shiftedRad)), 0.01), "cos(deg+360) matches cos(deg)");
	Require(NearFixed(Tan(baseRad), static_cast<double>(Tan(shiftedRad)), 0.02), "tan(deg+360) matches tan(deg)");

	const auto maxIn = fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max());
	const auto minIn = fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::min() + 1);
	const auto maxInMinusOne = fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max() - 1);
	Require(DegreesToRadians(maxIn).raw_value() > 0, "deg2rad(max_raw) stays positive");
	Require(DegreesToRadians(minIn).raw_value() < 0, "deg2rad(min_raw+1) stays negative");
	Require(DegreesToRadians(maxIn).raw_value() >= DegreesToRadians(maxInMinusOne).raw_value(), "deg2rad monotonic near positive boundary");
	RequireEqual(DegreesToRadians(fixed_t<16>::from_raw_unchecked(0)).raw_value(), 0, "deg2rad(0) raw is 0");

	CheckMathOpsByFracBits<1>("Q1");
	CheckMathOpsByFracBits<8>("Q8");
	CheckMathOpsByFracBits<14>("Q14");
	CheckMathOpsByFracBits<16>("Q16");
	CheckMathOpsByFracBits<24>("Q24");
	CheckMathOpsByFracBits<30>("Q30");

	CheckTanSingularityNeighborhood<8>("Q8", true, true);
	CheckTanSingularityNeighborhood<14>("Q14", true, true);
	CheckTanSingularityNeighborhood<16>("Q16", true, true);
	CheckTanSingularityNeighborhood<24>("Q24", true, true);
	CheckTanSingularityNeighborhood<30>("Q30", true, true);

	CheckTanDegreesSingularityNeighborhood<8>("Q8", true, true);
	CheckTanDegreesSingularityNeighborhood<14>("Q14", true, true);
	CheckTanDegreesSingularityNeighborhood<16>("Q16", true, true);
	CheckTanDegreesSingularityNeighborhood<24>("Q24", true, true);
	CheckTanDegreesSingularityNeighborhood<30>("Q30", true, true);

	const fixed_t<16> leftNear = FromFloat<16>(89.0);
	const fixed_t<16> rightNear = FromFloat<16>(91.0);
	const fixed_t<16> leftNearNeg = FromFloat<16>(-91.0);
	const fixed_t<16> rightNearNeg = FromFloat<16>(-89.0);
	Require(TanDegrees(leftNear).raw_value() < (std::numeric_limits<std::int32_t>::max() / 2), "tan_deg near 90-eps does not saturate");
	Require(TanDegrees(rightNear).raw_value() > (std::numeric_limits<std::int32_t>::min() / 2), "tan_deg near 90+eps does not saturate");
	Require(TanDegrees(leftNear).raw_value() > 0 && TanDegrees(rightNear).raw_value() < 0, "tan_deg sign flips across +90");
	Require(TanDegrees(leftNearNeg).raw_value() < (std::numeric_limits<std::int32_t>::max() / 2), "tan_deg near -90-eps does not saturate");
	Require(TanDegrees(rightNearNeg).raw_value() > (std::numeric_limits<std::int32_t>::min() / 2), "tan_deg near -90+eps does not saturate");
	Require(TanDegrees(leftNearNeg).raw_value() > 0 && TanDegrees(rightNearNeg).raw_value() < 0, "tan_deg sign flips across -90");

	RequireEqual(Private::TrigRawToFixedRaw<30>(-1), -4, "negative trig raw -1 upscales to -4 in Q30");
	RequireEqual(Private::TrigRawToFixedRaw<30>(std::numeric_limits<std::int32_t>::min() >> 2), std::numeric_limits<std::int32_t>::min(), "negative trig upscaling preserves sign-bit wrap");
	const auto sinNeg = Sin(FixedFromDoubleRuntime<16>(-0.5));
	const auto sinPos = Sin(FixedFromDoubleRuntime<16>(0.5));
	Require(sinNeg.raw_value() < 0, "Sin stays negative for negative input");
	Require(std::abs(static_cast<std::int64_t>(sinNeg.raw_value()) + static_cast<std::int64_t>(sinPos.raw_value())) <= 4, "Sin keeps near odd symmetry");
	RequireEqual(Private::TanRawTrigToFixedRaw<30>(-524288), std::numeric_limits<std::int32_t>::min() + 1, "first negative overflowing tan raw input saturates to INT_MIN+1");

	CheckDegreesTrigLargeSampleConsistency<8>("Q8");
	CheckDegreesTrigLargeSampleConsistency<16>("Q16");
	CheckDegreesTrigLargeSampleConsistency<24>("Q24");

	const fixed_t<30> angle30 = FromFloat<30>(0.75);
	const fixed_t<30> magnitude = Sin(angle30) * Sin(angle30) + Cos(angle30) * Cos(angle30);
	Require(std::abs(static_cast<std::int64_t>(magnitude.raw_value()) - static_cast<std::int64_t>(FromFloat<30>(1.0).raw_value())) <= (1 << 16), "sin^2 + cos^2 near 1 for Q30");

	const fixed_t<16> base = FromFloat<16>(0.37);
	const fixed_t<16> shifted = base + FromFloat<16>(6.2831853071795862);
	Require(NearDouble(static_cast<double>(Sin(base)), static_cast<double>(Sin(shifted)), 0.01), "sin periodicity");
	Require(NearDouble(static_cast<double>(Cos(base)), static_cast<double>(Cos(shifted)), 0.01), "cos periodicity");
	Require(NearDouble(static_cast<double>(Sin(FromFloat<16>(-1.1))), -static_cast<double>(Sin(FromFloat<16>(1.1))), 0.01), "sin negative angle odd symmetry");
	Require(NearDouble(static_cast<double>(Cos(FromFloat<16>(-1.1))), static_cast<double>(Cos(FromFloat<16>(1.1))), 0.01), "cos negative angle even symmetry");
	Require(Tan(FromFloat<16>(1.52)).raw_value() < (std::numeric_limits<std::int32_t>::max() / 2), "tan near pi/2-eps does not saturate");
	Require(Tan(FromFloat<16>(1.62)).raw_value() > (std::numeric_limits<std::int32_t>::min() / 2), "tan near pi/2+eps does not saturate");

	return FailedChecks == 0 ? 0 : 1;
}
