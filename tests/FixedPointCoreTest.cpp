#include "FixedPointTestCommon.h"

#include <type_traits>

using namespace fixedpoint;
using namespace fixedpoint_tests;

namespace
{
	constexpr double Q16MaxRepresentable =
		static_cast<double>(std::numeric_limits<std::int32_t>::max()) / static_cast<double>(1 << 16);
}

static_assert(std::is_constructible_v<fixed_t<16>, std::int32_t>);
static_assert(!std::is_constructible_v<fixed_t<16>, float>);
static_assert(!std::is_constructible_v<fixed_t<16>, double>);
static_assert(FromFloat<16>(1.5).raw_value() == 98304);
static_assert(FromFloat<16>(-32768.0).raw_value() == std::numeric_limits<std::int32_t>::min());
static_assert(FromFloat<16>(Q16MaxRepresentable).raw_value() == std::numeric_limits<std::int32_t>::max());
static_assert(fixed_cast<8>(FromFloat<16>(1.5)).raw_value() == 384);
static_assert(fixed_t<16>(std::int32_t(1)).raw_value() == (1 << 16));
static_assert(fixed_t<16>(std::uint32_t(1u << 17)).raw_value() == 0);
static_assert(fixed_t<16>(std::uint64_t(1ull << 48)).raw_value() == 0);
static_assert(fixed_t<16>(std::int64_t(-((1ll << 32) + 2ll))).raw_value() == (-2 * (1 << 16)));
static_assert(fixed_t<8>(std::uint8_t(2)).raw_value() == (2 << 8));
static_assert(fixed_t<8>(std::int16_t(-3)).raw_value() == (-3 * (1 << 8)));
static_assert(fixed_t<1>(std::uint32_t(3)).raw_value() == 6);
static_assert(fixed_t<30>(std::uint32_t(5)).raw_value() == (1 << 30));
static_assert(std::is_same_v<decltype(FromFloat<16>(1.5) + std::int32_t(1)), fixed_t<16>>);
static_assert(std::is_same_v<decltype(std::uint32_t(1) + FromFloat<16>(1.5)), fixed_t<16>>);
static_assert(std::is_same_v<decltype(FromFloat<16>(1.5) * std::int64_t(2)), fixed_t<16>>);
static_assert(std::is_same_v<decltype(std::uint64_t(2) / FromFloat<16>(0.5)), fixed_t<16>>);
static_assert((fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::min()) / std::int32_t(-1)).raw_value() == std::numeric_limits<std::int32_t>::min());
static_assert((fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::min()) / FromFloat<16>(1.0)).raw_value() == std::numeric_limits<std::int32_t>::min());
static_assert((std::int32_t(-32768) / FromFloat<16>(1.0)).raw_value() == std::numeric_limits<std::int32_t>::min());
static_assert((FromFloat<16>(2.0) / fixed_t<1>::from_raw_unchecked(0)).raw_value() == std::numeric_limits<std::int32_t>::max());
static_assert((FromFloat<16>(-2.0) / fixed_t<1>::from_raw_unchecked(0)).raw_value() == (std::numeric_limits<std::int32_t>::min() + 1));
static_assert((-fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::min())).raw_value() == std::numeric_limits<std::int32_t>::min());
static_assert(fixed_cast<30>(fixed_t<1>::from_raw_unchecked(-1)).raw_value() == static_cast<std::int32_t>(0xE0000000u));
static_assert((fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max()) + fixed_t<16>::from_raw_unchecked(1)).raw_value() == std::numeric_limits<std::int32_t>::min());
static_assert((fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::min()) - fixed_t<16>::from_raw_unchecked(1)).raw_value() == std::numeric_limits<std::int32_t>::max());
static_assert((fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max()) * FromFloat<16>(2.0)).raw_value() == -2);
static_assert(mul_wide(fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max()), FromFloat<16>(2.0)).raw_value() == -32768);
static_assert(fixed_t<1>::from_raw_unchecked(-1) == fixed_t<30>::from_raw_unchecked(static_cast<std::int32_t>(0xE0000000u)));
static_assert(fixed_t<1>::from_raw_unchecked(-1) < fixed_t<30>::from_raw_unchecked(static_cast<std::int32_t>(0xF0000000u)));

int main()
{
	const fixed_t<16> base = FromFloat<16>(5.125);
	const fixed_t<16> half = FromFloat<16>(0.5);
	const fixed_t<16> negSeven = fixed_t<16>(-7);

	RequireEqual(fixed_t<16>(std::int32_t(1)).raw_value(), 1 << 16, "std::int32_t constructor scales into raw domain");
	RequireEqual(fixed_t<16>(std::uint32_t(1u << 17)).raw_value(), 0, "std::uint32_t constructor keeps low-32 wrap semantics");
	RequireEqual(fixed_t<16>(std::uint32_t((1u << 16) + 3u)).raw_value(), fixed_t<16>(std::uint32_t(3)).raw_value(), "std::uint32_t constructor wraps before raw scaling");
	RequireEqual(fixed_t<16>(std::uint64_t(1ull << 48)).raw_value(), 0, "std::uint64_t constructor keeps low-32 wrap semantics");
	RequireEqual(fixed_t<16>(std::int64_t(-((1ll << 32) + 2ll))).raw_value(), -2 * (1 << 16), "std::int64_t constructor wraps large negatives through low-32 semantics");
	RequireEqual(fixed_t<8>(std::uint8_t(2)).raw_value(), 2 << 8, "std::uint8_t constructor scales");
	RequireEqual(fixed_t<8>(std::int16_t(-3)).raw_value(), -3 * (1 << 8), "std::int16_t constructor preserves sign");
	RequireEqual(fixed_t<1>(std::uint32_t(3)).raw_value(), 6, "Q1 constructor scales");
	RequireEqual(fixed_t<30>(std::uint32_t(5)).raw_value(), 1 << 30, "Q30 constructor wraps after low-32 conversion");
	RequireEqual(fixed_t<16>(std::int32_t(-7)).raw_value(), -7 * (1 << 16), "signed constructor preserves scaling semantics");

	Require(NearFixed(base + std::int32_t(1), 6.125, 0.001), "fixed + std::int32_t");
	Require(NearFixed(std::uint32_t(1) + base, 6.125, 0.001), "std::uint32_t + fixed");
	Require(NearFixed(std::int32_t(7) - base, 1.875, 0.001), "std::int32_t - fixed");
	Require(NearFixed(base * std::int64_t(2), 10.25, 0.001), "fixed * std::int64_t");
	Require(NearFixed(base / std::uint64_t(2), 2.5625, 0.001), "fixed / std::uint64_t");
	Require(NearFixed(std::uint64_t(2) / half, 4.0, 0.001), "std::uint64_t / fixed");
	Require(NearFixed(negSeven / std::uint32_t(2), -3.5, 0.001), "negative fixed / std::uint32_t keeps signed division");
	Require(NearFixed(negSeven / std::uint64_t(2), -3.5, 0.001), "negative fixed / std::uint64_t keeps signed division");

	fixed_t<16> addAssign = base;
	fixed_t<16> subAssign = base;
	fixed_t<16> mulAssign = base;
	fixed_t<16> divAssign = base;
	addAssign += std::int32_t(1);
	subAssign -= std::uint32_t(1);
	mulAssign *= std::int64_t(2);
	divAssign /= std::uint64_t(2);
	Require(base > std::int32_t(5), "fixed compares greater than integer");
	Require(FromFloat<16>(5.0) == std::int32_t(5), "fixed equals integer");
	Require(std::uint64_t(6) > base, "integer compares greater than fixed");
	Require(std::numeric_limits<std::uint64_t>::max() > base, "huge std::uint64_t compares greater than fixed");
	Require(std::numeric_limits<std::int64_t>::min() < base, "huge negative std::int64_t compares less than fixed");
	Require(NearFixed(addAssign, 6.125, 0.001), "+= integer");
	Require(NearFixed(subAssign, 4.125, 0.001), "-= integer");
	Require(NearFixed(mulAssign, 10.25, 0.001), "*= integer");
	Require(NearFixed(divAssign, 2.5625, 0.001), "/= integer");

	const fixed_t<16> zero = fixed_t<16>::from_raw_unchecked(0);
	const fixed_t<16> oneRaw = fixed_t<16>::from_raw_unchecked(1 << 16);
	RequireEqual((zero + std::uint64_t(1ull << 48)).raw_value(), zero.raw_value(), "std::uint64_t add wraps to zero at raw scale");
	RequireEqual((oneRaw * std::uint64_t((1ull << 32) + 3ull)).raw_value(), (oneRaw * std::int32_t(3)).raw_value(), "std::uint64_t multiply keeps wrapped low-32 semantics");
	RequireEqual(fixed_t<1>(1).raw_value(), 2, "FracBits=1 boundary");
	RequireEqual(fixed_t<30>(1).raw_value(), 1 << 30, "FracBits=30 boundary");

	constexpr fixed_t<8> a8 = FromFloat<8>(1.5);
	constexpr fixed_t<12> b12 = FromFloat<12>(2.25);
	const auto sum = a8 + b12;
	const auto diff = b12 - a8;
	Require((std::is_same_v<decltype(sum), const fixed_t<8>>), "cross-frac add result uses min frac bits");
	Require((std::is_same_v<decltype(diff), const fixed_t<8>>), "cross-frac subtract result uses min frac bits");
	RequireEqual(static_cast<float>(sum), 3.75f, "cross-frac add value");
	RequireEqual(static_cast<float>(diff), 0.75f, "cross-frac subtract value");

	constexpr fixed_t<20> a20 = FromFloat<20>(0.5);
	constexpr fixed_t<12> quarter12 = FromFloat<12>(0.25);
	const auto product = a20 * quarter12;
	const auto quotient = a20 / quarter12;
	Require((std::is_same_v<decltype(product), const fixed_t<12>>), "cross-frac multiply result uses min frac bits");
	Require((std::is_same_v<decltype(quotient), const fixed_t<20>>), "cross-frac divide result keeps left frac bits");
	Require(NearFixed(product, 0.125, 0.001), "cross-frac multiply value");
	Require(NearFixed(quotient, 2.0, 0.001), "cross-frac divide value");

	constexpr fixed_t<16> manualA = FromFloat<16>(1.25);
	constexpr fixed_t<10> manualB = FromFloat<10>(0.75);
	const fixed_t<14> manualResult = manualA + manualB;
	const auto manualDefault = manualA + manualB;
	Require(NearFixed(manualResult, 2.0, 0.001), "manual target fracbits assignment preserves value");
	Require((std::is_same_v<decltype(manualDefault), const fixed_t<10>>), "manual default add result uses min frac bits");

	RequireEqual((fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max()) + fixed_t<16>::from_raw_unchecked(1)).raw_value(), std::numeric_limits<std::int32_t>::min(), "add wraps INT_MAX + 1");
	RequireEqual((fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::min()) - fixed_t<16>::from_raw_unchecked(1)).raw_value(), std::numeric_limits<std::int32_t>::max(), "subtract wraps INT_MIN - 1");
	RequireEqual((fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max()) * FromFloat<16>(2.0)).raw_value(), -2, "multiply wraps low 32 bits");
	RequireEqual(mul_wide(fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max()), FromFloat<16>(2.0)).raw_value(), -32768, "mul_wide wraps low 32 bits");

	constexpr auto negativeHalfQ1 = fixed_t<1>::from_raw_unchecked(-1);
	constexpr auto negativeHalfQ30 = fixed_t<30>::from_raw_unchecked(static_cast<std::int32_t>(0xE0000000u));
	constexpr auto negativeQuarterQ30 = fixed_t<30>::from_raw_unchecked(static_cast<std::int32_t>(0xF0000000u));
	Require(negativeHalfQ1 == negativeHalfQ30, "negative mixed-frac equality");
	Require(negativeHalfQ1 != negativeQuarterQ30, "negative mixed-frac inequality");
	Require(negativeHalfQ1 < negativeQuarterQ30, "negative mixed-frac ordering");
	Require(negativeQuarterQ30 > negativeHalfQ1, "negative mixed-frac reverse ordering");
	Require(negativeHalfQ1 <= negativeHalfQ30, "negative mixed-frac <=");
	Require(negativeHalfQ30 >= negativeHalfQ1, "negative mixed-frac >=");

	const fixed_t<16> fixedMinRaw = fixed_t<16>::from_raw_unchecked(std::numeric_limits<std::int32_t>::min());
	const fixed_t<16> fixedOne = FromFloat<16>(1.0);
	RequireEqual((fixedMinRaw / std::int32_t(-1)).raw_value(), std::numeric_limits<std::int32_t>::min(), "INT_MIN / -1 wraps on fixed/integer path");
	RequireEqual((fixedMinRaw / fixedOne).raw_value(), std::numeric_limits<std::int32_t>::min(), "exact INT_MIN quotient remains INT_MIN on fixed/fixed path");
	RequireEqual((std::int32_t(-32768) / fixedOne).raw_value(), std::numeric_limits<std::int32_t>::min(), "exact INT_MIN quotient remains INT_MIN on integer/fixed path");
	RequireEqual((FromFloat<16>(2.0) / fixed_t<10>::from_raw_unchecked(0)).raw_value(), std::numeric_limits<std::int32_t>::max(), "positive divide by zero saturates");
	RequireEqual((FromFloat<16>(-2.0) / fixed_t<10>::from_raw_unchecked(0)).raw_value(), std::numeric_limits<std::int32_t>::min() + 1, "negative divide by zero saturates");

	fixed_t<16> positive = FromFloat<16>(1.5);
	fixed_t<16> negative = FromFloat<16>(-1.5);
	positive /= fixed_t<12>::from_raw_unchecked(0);
	negative /= fixed_t<12>::from_raw_unchecked(0);
	RequireEqual(positive.raw_value(), std::numeric_limits<std::int32_t>::max(), "positive /= 0 saturates");
	RequireEqual(negative.raw_value(), std::numeric_limits<std::int32_t>::min() + 1, "negative /= 0 saturates");
	RequireEqual(fixed_t<8>(fixed_t<16>::from_raw_unchecked(-257)).raw_value(), -2, "negative downscale truncates toward negative arithmetic shift contract");

	constexpr fixed_t<14> start = FromFloat<14>(1.125);
	constexpr fixed_t<10> other = FromFloat<10>(0.375);
	fixed_t<14> compoundAdd = start;
	compoundAdd += other;
	fixed_t<14> compoundMul = start;
	compoundMul *= other;
	RequireEqual(compoundAdd.raw_value(), fixed_t<14>(start + other).raw_value(), "+= matches binary + then lhs cast");
	RequireEqual(compoundMul.raw_value(), fixed_t<14>(start * other).raw_value(), "*= matches binary * then lhs cast");
	Require(NearFixed(mul_wide(FromFloat<16>(1.5), FromFloat<10>(0.75)), 1.125, 0.001), "mul_wide numeric correctness");
	Require((std::is_same_v<decltype(mul_wide(FromFloat<20>(0.5), FromFloat<20>(0.5))), fixed_t<30>>), "mul_wide clamps result frac bits to 30");
	Require(NearFixed(mul_wide(FromFloat<20>(0.5), FromFloat<20>(0.5)), 0.25, 0.001), "mul_wide boundary value");

	fixed_t<14> addSubValue = FromFloat<14>(1.0);
	addSubValue += FromFloat<16>(0.5);
	addSubValue -= FromFloat<10>(0.25);
	fixed_t<14> mulDivValue = FromFloat<14>(1.5);
	mulDivValue *= FromFloat<16>(2.0);
	mulDivValue /= FromFloat<10>(4.0);
	Require(NearFixed(addSubValue, 1.25, 0.001), "cross-frac +=/-= preserves expected value");
	Require(NearFixed(mulDivValue, 0.75, 0.001), "cross-frac *= and /= preserves expected value");
	constexpr fixed_t<16> wide = FromFloat<16>(1.5);
	constexpr fixed_t<10> narrow = FromFloat<10>(0.75);
	Require((std::is_same_v<decltype(mul_wide(wide, narrow)), fixed_t<26>>), "mul_wide returns high precision explicit path");

	constexpr std::int32_t sampleCount = 200000;
	constexpr double maxRepresentable = static_cast<double>(std::numeric_limits<std::int32_t>::max()) / static_cast<double>(1 << 16);
	constexpr double maxRelBudget = 1.0e-2;
	constexpr double meanRelBudget = 3.0e-5;
	constexpr double eps = 1.0e-12;
	constexpr double lsb = 1.0 / static_cast<double>(1 << 16);
	constexpr double reprThresholdRel = 0.01;
	std::uint32_t stateA = 0x1234ABCDu;
	std::uint32_t stateB = 0x89ABCDE1u;
	double maxAlgoRel = 0.0;
	double sumAlgoRel = 0.0;
	std::int32_t included = 0;
	for (std::int32_t index = 0; index < sampleCount; ++index)
	{
		stateA = stateA * 1664525u + 1013904223u;
		stateB = stateB * 22695477u + 1u;
		const std::int32_t numRaw = static_cast<std::int32_t>((stateA >> 1) & 0x3FFFFFu) - (1 << 21);
		std::int32_t denRaw = static_cast<std::int32_t>((stateB >> 2) & 0x1FFFFFu) - (1 << 20);
		if (denRaw == 0)
		{
			denRaw = 1;
		}
		const fixed_t<16> num = fixed_t<16>::from_raw_unchecked(numRaw);
		const fixed_t<16> den = fixed_t<16>::from_raw_unchecked(denRaw);
		const double got = static_cast<double>(num / den);
		const double exact = static_cast<double>(num) / static_cast<double>(den);
		if (std::abs(exact) > maxRepresentable)
		{
			continue;
		}
		const double rel = std::abs(got - exact) / std::max(std::abs(exact), eps);
		const double quantFloorRel = (0.5 * lsb) / std::max(std::abs(exact), eps);
		if (quantFloorRel > reprThresholdRel)
		{
			continue;
		}
		const double algoRel = std::max(0.0, rel - quantFloorRel);
		sumAlgoRel += algoRel;
		++included;
		maxAlgoRel = std::max(maxAlgoRel, algoRel);
	}
	const double meanAlgoRel = included > 0 ? (sumAlgoRel / static_cast<double>(included)) : 0.0;
	Require(included > 0, "division approx includes representable samples");
	Require(maxAlgoRel <= maxRelBudget, "division approx algo max relative error budget");
	Require(meanAlgoRel <= meanRelBudget, "division approx algo mean relative error budget");

	return FailedChecks == 0 ? 0 : 1;
}
