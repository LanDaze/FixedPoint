#pragma once

// FixedPoint single-header distribution.
// Configure FIXEDPOINT_NAMESPACE below if this copied header should live in a project namespace.

// BEGIN FixedPoint/FixedPoint.h

#ifndef FIXEDPOINT_NAMESPACE
#define FIXEDPOINT_NAMESPACE fixedpoint
#endif

#define FIXEDPOINT_BUILDING_PUBLIC_HEADER 1

#ifndef FIXEDPOINT_FORCEINLINE
#if defined(_MSC_VER)
#define FIXEDPOINT_FORCEINLINE __forceinline
#else
#define FIXEDPOINT_FORCEINLINE inline __attribute__((always_inline))
#endif
#endif

#include <bit>
#include <concepts>
#include <compare>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace FIXEDPOINT_NAMESPACE
{
	static_assert(sizeof(std::int32_t) == 4 && sizeof(std::uint32_t) == 4, "fixed_t requires 32-bit std::int32_t/std::uint32_t.");
	static_assert(sizeof(std::int64_t) == 8 && sizeof(std::uint64_t) == 8, "fixed_t requires 64-bit std::int64_t/std::uint64_t.");
	static_assert(std::bit_cast<std::uint32_t>(std::int32_t(-1)) == ~std::uint32_t(0), "fixed_t requires two's-complement std::int32_t representation.");
	static_assert(std::bit_cast<std::uint64_t>(std::int64_t(-1)) == ~std::uint64_t(0), "fixed_t requires two's-complement std::int64_t representation.");
	static_assert((std::int32_t(-2) >> 1) == -1, "fixed_t requires arithmetic right shift for std::int32_t.");
	static_assert((std::int64_t(-2) >> 1) == -1, "fixed_t requires arithmetic right shift for std::int64_t.");

	template <typename T>
	concept supported_integer =
		std::same_as<std::remove_cvref_t<T>, std::int32_t> ||
		std::same_as<std::remove_cvref_t<T>, std::uint32_t> ||
		std::same_as<std::remove_cvref_t<T>, std::int64_t> ||
		std::same_as<std::remove_cvref_t<T>, std::uint64_t>;

	template <std::int32_t FracBits>
	class fixed_t;

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	constexpr auto operator+(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right);

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	constexpr auto operator-(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right);

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	constexpr auto operator*(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right);

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	constexpr auto operator/(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right);

	namespace Private
	{
		FIXEDPOINT_FORCEINLINE constexpr std::uint32_t SignedToUnsignedBits(const std::int32_t Value)
		{
			return std::bit_cast<std::uint32_t>(Value);
		}

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t UnsignedBitsToSigned(const std::uint32_t Bits)
		{
			return std::bit_cast<std::int32_t>(Bits);
		}

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t NarrowToSignedWrap(const std::int64_t Value)
		{
			return UnsignedBitsToSigned(static_cast<std::uint32_t>(static_cast<std::uint64_t>(Value)));
		}

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t WrapAdd(const std::int32_t Left, const std::int32_t Right)
		{
			return UnsignedBitsToSigned(SignedToUnsignedBits(Left) + SignedToUnsignedBits(Right));
		}

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t WrapSub(const std::int32_t Left, const std::int32_t Right)
		{
			return UnsignedBitsToSigned(SignedToUnsignedBits(Left) - SignedToUnsignedBits(Right));
		}

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t WrapNegate(const std::int32_t Value)
		{
			return UnsignedBitsToSigned(std::uint32_t(0) - SignedToUnsignedBits(Value));
		}

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t WrapLeftShift(const std::int32_t Value, const std::int32_t ShiftBits)
		{
			return UnsignedBitsToSigned(SignedToUnsignedBits(Value) << ShiftBits);
		}

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t ArithmeticShiftRight(const std::int32_t Value, const std::int32_t ShiftBits)
		{
			return Value >> ShiftBits;
		}

		consteval std::int64_t RoundToInt64(const double Value)
		{
			return Value >= 0.0 ? static_cast<std::int64_t>(Value + 0.5) : static_cast<std::int64_t>(Value - 0.5);
		}

		template <typename IntType>
			requires std::integral<std::remove_cvref_t<IntType>>
		FIXEDPOINT_FORCEINLINE constexpr std::uint32_t ConstructorIntegerLow32Bits(const IntType Value)
		{
			return static_cast<std::uint32_t>(Value);
		}

		template <std::int32_t FracBits, typename IntType>
			requires std::integral<std::remove_cvref_t<IntType>>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t ConstructorIntegerToScaledRawWrap(const IntType Value)
		{
			return UnsignedBitsToSigned(ConstructorIntegerLow32Bits(Value) << FracBits);
		}
	}

	template <std::int32_t FracBits>
	class fixed_t final
	{
	public:
		using raw_type = std::int32_t;
		static constexpr std::int32_t frac_bits = FracBits;
		static constexpr std::int32_t scale_bits = FracBits;
		static constexpr std::int64_t scale = (1ll << FracBits);

		static_assert(FracBits >= 1 && FracBits <= 30, "fixed_t<FracBits>: FracBits must be in [1, 30].");

		constexpr fixed_t() = default;

		template <typename IntType>
			requires std::integral<std::remove_cvref_t<IntType>>
		explicit constexpr fixed_t(const IntType IntegerValue)
			: RawValue(Private::ConstructorIntegerToScaledRawWrap<FracBits>(IntegerValue))
		{
		}

		template <std::int32_t OtherFracBits>
		constexpr fixed_t(const fixed_t<OtherFracBits> Other)
		{
			RawValue = AlignRawBetween<FracBits, OtherFracBits>(Other.raw_value());
		}

		template <typename FloatType>
			requires std::floating_point<std::remove_cvref_t<FloatType>>
		explicit fixed_t(FloatType) = delete;

		template <std::int32_t OtherFracBits>
		constexpr fixed_t& operator=(const fixed_t<OtherFracBits> Other)
		{
			RawValue = AlignRawBetween<FracBits, OtherFracBits>(Other.raw_value());
			return *this;
		}

		static constexpr fixed_t from_raw_unchecked(const raw_type Raw)
		{
			fixed_t Value;
			Value.RawValue = Raw;
			return Value;
		}

		constexpr raw_type raw_value() const
		{
			return RawValue;
		}

		explicit constexpr operator float() const
		{
			return static_cast<float>(RawValue) / static_cast<float>(scale);
		}

		explicit constexpr operator double() const
		{
			return static_cast<double>(RawValue) / static_cast<double>(scale);
		}

		constexpr fixed_t operator+() const
		{
			return *this;
		}

		constexpr fixed_t operator-() const
		{
			return from_raw_unchecked(Private::WrapNegate(RawValue));
		}

		template <std::int32_t OtherFracBits>
		constexpr fixed_t& operator+=(const fixed_t<OtherFracBits> Other)
		{
			*this = fixed_t<FracBits>(*this + Other);
			return *this;
		}

		template <std::int32_t OtherFracBits>
		constexpr fixed_t& operator-=(const fixed_t<OtherFracBits> Other)
		{
			*this = fixed_t<FracBits>(*this - Other);
			return *this;
		}

		template <std::int32_t OtherFracBits>
		constexpr fixed_t& operator*=(const fixed_t<OtherFracBits> Other)
		{
			*this = fixed_t<FracBits>(*this * Other);
			return *this;
		}

		template <std::int32_t OtherFracBits>
		constexpr fixed_t& operator/=(const fixed_t<OtherFracBits> Other)
		{
			*this = fixed_t<FracBits>(*this / Other);
			return *this;
		}

		template <supported_integer IntType>
		constexpr fixed_t& operator+=(const IntType Other)
		{
			*this = fixed_t<FracBits>(*this + Other);
			return *this;
		}

		template <supported_integer IntType>
		constexpr fixed_t& operator-=(const IntType Other)
		{
			*this = fixed_t<FracBits>(*this - Other);
			return *this;
		}

		template <supported_integer IntType>
		constexpr fixed_t& operator*=(const IntType Other)
		{
			*this = fixed_t<FracBits>(*this * Other);
			return *this;
		}

		template <supported_integer IntType>
		constexpr fixed_t& operator/=(const IntType Other)
		{
			*this = fixed_t<FracBits>(*this / Other);
			return *this;
		}

		friend constexpr bool operator==(const fixed_t Left, const fixed_t Right)
		{
			return Left.RawValue == Right.RawValue;
		}

		friend constexpr bool operator!=(const fixed_t Left, const fixed_t Right)
		{
			return Left.RawValue != Right.RawValue;
		}

		friend constexpr bool operator<(const fixed_t Left, const fixed_t Right)
		{
			return Left.RawValue < Right.RawValue;
		}

		friend constexpr bool operator<=(const fixed_t Left, const fixed_t Right)
		{
			return Left.RawValue <= Right.RawValue;
		}

		friend constexpr bool operator>(const fixed_t Left, const fixed_t Right)
		{
			return Left.RawValue > Right.RawValue;
		}

		friend constexpr bool operator>=(const fixed_t Left, const fixed_t Right)
		{
			return Left.RawValue >= Right.RawValue;
		}

		friend constexpr auto operator<=>(const fixed_t Left, const fixed_t Right)
		{
			return Left.RawValue <=> Right.RawValue;
		}

	private:
		template <std::int32_t AFracBits, std::int32_t BFracBits>
		static consteval std::int32_t MinFracBits()
		{
			return AFracBits < BFracBits ? AFracBits : BFracBits;
		}

		template <std::int32_t ToFracBits, std::int32_t FromFracBits>
		static constexpr raw_type AlignRawBetween(const std::int32_t FromRawValue)
		{
			if constexpr (ToFracBits == FromFracBits)
			{
				return static_cast<raw_type>(FromRawValue);
			}
			else if constexpr (ToFracBits > FromFracBits)
			{
				constexpr std::int32_t ShiftBits = ToFracBits - FromFracBits;
				return Private::WrapLeftShift(FromRawValue, ShiftBits);
			}
			else
			{
				constexpr std::int32_t ShiftBits = FromFracBits - ToFracBits;
				return Private::ArithmeticShiftRight(FromRawValue, ShiftBits);
			}
		}

		template <std::int32_t OtherFracBits>
		static constexpr raw_type AlignRawFrom(const std::int32_t OtherRawValue)
		{
			return AlignRawBetween<FracBits, OtherFracBits>(OtherRawValue);
		}

		raw_type RawValue = 0;
	};

	static_assert(std::is_trivially_copyable_v<fixed_t<1>>);
	static_assert(std::is_standard_layout_v<fixed_t<1>>);
	static_assert(sizeof(fixed_t<1>) == sizeof(std::int32_t));

	static_assert(std::is_trivially_copyable_v<fixed_t<16>>);
	static_assert(std::is_standard_layout_v<fixed_t<16>>);
	static_assert(sizeof(fixed_t<16>) == sizeof(std::int32_t));

	static_assert(std::is_trivially_copyable_v<fixed_t<30>>);
	static_assert(std::is_standard_layout_v<fixed_t<30>>);
	static_assert(sizeof(fixed_t<30>) == sizeof(std::int32_t));

	template <std::int32_t FracBits>
	consteval double FromFloatMinValue()
	{
		constexpr double Scale = static_cast<double>(fixed_t<FracBits>::scale);
		return static_cast<double>(std::numeric_limits<std::int32_t>::min()) / Scale;
	}

	template <std::int32_t FracBits>
	consteval double FromFloatMaxValue()
	{
		constexpr double Scale = static_cast<double>(fixed_t<FracBits>::scale);
		return static_cast<double>(std::numeric_limits<std::int32_t>::max()) / Scale;
	}

	template <std::int32_t FracBits>
	consteval bool IsValidFromFloatInput(const double Value)
	{
		return (Value == Value) && Value >= FromFloatMinValue<FracBits>() && Value <= FromFloatMaxValue<FracBits>();
	}

	template <std::int32_t FracBits>
	consteval fixed_t<FracBits> FromFloat(const double Value)
	{
		if (!IsValidFromFloatInput<FracBits>(Value))
		{
			throw "FromFloat requires a finite value within fixed_t<FracBits> representable range.";
		}
		constexpr double Scale = static_cast<double>(1ll << FracBits);
		const std::int64_t Rounded = Private::RoundToInt64(Value * Scale);
		return fixed_t<FracBits>::from_raw_unchecked(static_cast<typename fixed_t<FracBits>::raw_type>(Rounded));
	}

	template <typename T>
	struct is_fixed_point : std::false_type
	{
	};

	template <std::int32_t FracBits>
	struct is_fixed_point<fixed_t<FracBits>> : std::true_type
	{
	};

	template <typename T>
	inline constexpr bool is_fixed_point_v = is_fixed_point<std::remove_cvref_t<T>>::value;
}

// BEGIN FixedPoint/FixedPointMath.h

#ifndef FIXEDPOINT_BUILDING_PUBLIC_HEADER
#error "FixedPoint.h is the only public FixedPoint include. Include <FixedPoint/FixedPoint.h> instead."
#endif

// BEGIN FixedPoint/FixedPointLut.h

#ifndef FIXEDPOINT_BUILDING_PUBLIC_HEADER
#error "FixedPoint.h is the only public FixedPoint include. Include <FixedPoint/FixedPoint.h> instead."
#endif

// BEGIN FixedPoint/FixedPointOps.h

#ifndef FIXEDPOINT_BUILDING_PUBLIC_HEADER
#error "FixedPoint.h is the only public FixedPoint include. Include <FixedPoint/FixedPoint.h> instead."
#endif


#include <algorithm>
#include <bit>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace FIXEDPOINT_NAMESPACE
{
	namespace Private
	{
		enum class EIntegerCompareOp : std::uint8_t
		{
			Eq,
			Ne,
			Lt,
			Le,
			Gt,
			Ge,
		};

		template <typename IntType>
		using integer_unsigned_t = std::make_unsigned_t<std::remove_cvref_t<IntType>>;

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t ClampFracBits(const std::int32_t FracBits)
		{
			return FracBits < 1 ? 1 : (FracBits > 30 ? 30 : FracBits);
		}

		template <std::int32_t DenFracBits>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t ApproxDivideRawSameFracAsNumerator(const std::int32_t NumRaw, const std::int32_t DenRaw);

		template <supported_integer IntType>
		FIXEDPOINT_FORCEINLINE constexpr std::uint32_t IntegerLow32Bits(const IntType Value)
		{
			return static_cast<std::uint32_t>(static_cast<integer_unsigned_t<IntType>>(Value));
		}

		template <std::int32_t FracBits, supported_integer IntType>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t IntegerToScaledRawWrap(const IntType Value)
		{
			return UnsignedBitsToSigned(IntegerLow32Bits(Value) << FracBits);
		}

		template <supported_integer IntType>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t IntegerToRawWrap(const IntType Value)
		{
			return UnsignedBitsToSigned(IntegerLow32Bits(Value));
		}

		template <supported_integer IntType>
		FIXEDPOINT_FORCEINLINE constexpr bool IntegerIsZero(const IntType Value)
		{
			return Value == 0;
		}

		template <supported_integer IntType>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t MultiplyRawByIntegerWrap(const std::int32_t RawValue, const IntType Value)
		{
			return UnsignedBitsToSigned(SignedToUnsignedBits(RawValue) * IntegerLow32Bits(Value));
		}

		template <supported_integer IntType>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t DivideRawByIntegerFast(const std::int32_t NumeratorRaw, const IntType Denominator)
		{
			if (IntegerIsZero(Denominator))
			{
				return NumeratorRaw >= 0 ? std::numeric_limits<std::int32_t>::max() : (std::numeric_limits<std::int32_t>::min() + 1);
			}

			if constexpr (std::signed_integral<std::remove_cvref_t<IntType>>)
			{
				const std::int64_t SignedDenominator = static_cast<std::int64_t>(Denominator);
				if (NumeratorRaw == std::numeric_limits<std::int32_t>::min() && SignedDenominator == -1)
				{
					return std::numeric_limits<std::int32_t>::min();
				}

				const std::int64_t Quotient = static_cast<std::int64_t>(NumeratorRaw) / SignedDenominator;
				return static_cast<std::int32_t>(Quotient);
			}
			else
			{
				const std::uint64_t UnsignedDenominator = static_cast<std::uint64_t>(Denominator);
				const bool bNegative = NumeratorRaw < 0;
				const std::uint64_t UnsignedNumerator = bNegative
					? static_cast<std::uint64_t>(-static_cast<std::int64_t>(NumeratorRaw))
					: static_cast<std::uint64_t>(NumeratorRaw);
				const std::uint64_t UnsignedQuotient = UnsignedNumerator / UnsignedDenominator;
				const std::int64_t SignedQuotient = bNegative ? -static_cast<std::int64_t>(UnsignedQuotient) : static_cast<std::int64_t>(UnsignedQuotient);
				return static_cast<std::int32_t>(SignedQuotient);
			}
		}

		template <std::int32_t FracBits, supported_integer IntType>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t DivideIntegerByRawFast(const IntType Numerator, const std::int32_t DenominatorRaw)
		{
			return ApproxDivideRawSameFracAsNumerator<FracBits>(IntegerToScaledRawWrap<FracBits>(Numerator), DenominatorRaw);
		}

		template <std::int32_t DenFracBits>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t ApproxDivideRawSameFracAsNumerator(const std::int32_t NumRaw, const std::int32_t DenRaw)
		{
			if (DenRaw == 0)
			{
				return NumRaw >= 0 ? std::numeric_limits<std::int32_t>::max() : (std::numeric_limits<std::int32_t>::min() + 1);
			}

			// Performance-first deterministic path: exact fixed-point divide in integer domain.
			const std::int64_t Numerator = static_cast<std::int64_t>(NumRaw) * (std::int64_t(1) << DenFracBits);
			const std::int64_t Quotient = Numerator / static_cast<std::int64_t>(DenRaw);
			if (Quotient > static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max()))
			{
				return std::numeric_limits<std::int32_t>::max();
			}
			if (Quotient < static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::min()))
			{
				return std::numeric_limits<std::int32_t>::min() + 1;
			}
			return static_cast<std::int32_t>(Quotient);
		}

		template <std::int32_t ToFracBits, std::int32_t FromFracBits>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t AlignRawTo(const std::int32_t RawValue)
		{
			if constexpr (ToFracBits == FromFracBits)
			{
				return RawValue;
			}
			else if constexpr (ToFracBits > FromFracBits)
			{
				constexpr std::int32_t ShiftBits = ToFracBits - FromFracBits;
				return WrapLeftShift(RawValue, ShiftBits);
			}
			else
			{
				constexpr std::int32_t ShiftBits = FromFracBits - ToFracBits;
				return ArithmeticShiftRight(RawValue, ShiftBits);
			}
		}

		template <std::int32_t CompareFracBits, std::int32_t FromFracBits>
		FIXEDPOINT_FORCEINLINE constexpr std::int64_t AlignRawForCompareToMax(const std::int32_t RawValue)
		{
			if constexpr (CompareFracBits == FromFracBits)
			{
				return static_cast<std::int64_t>(RawValue);
			}
			else
			{
				constexpr std::int32_t ShiftBits = CompareFracBits - FromFracBits;
				return static_cast<std::int64_t>(RawValue) * (std::int64_t(1) << ShiftBits);
			}
		}

		template <EIntegerCompareOp Op>
		FIXEDPOINT_FORCEINLINE constexpr bool ApplyCompareFromRaw(const std::int64_t FixedRaw, const std::int64_t IntegerRaw)
		{
			if constexpr (Op == EIntegerCompareOp::Eq)
			{
				return FixedRaw == IntegerRaw;
			}
			else if constexpr (Op == EIntegerCompareOp::Ne)
			{
				return FixedRaw != IntegerRaw;
			}
			else if constexpr (Op == EIntegerCompareOp::Lt)
			{
				return FixedRaw < IntegerRaw;
			}
			else if constexpr (Op == EIntegerCompareOp::Le)
			{
				return FixedRaw <= IntegerRaw;
			}
			else if constexpr (Op == EIntegerCompareOp::Gt)
			{
				return FixedRaw > IntegerRaw;
			}
			else
			{
				return FixedRaw >= IntegerRaw;
			}
		}

		template <EIntegerCompareOp Op>
		FIXEDPOINT_FORCEINLINE constexpr bool ApplyCompareFromRaw32(const std::int32_t FixedRaw, const std::int32_t IntegerRaw)
		{
			if constexpr (Op == EIntegerCompareOp::Eq)
			{
				return FixedRaw == IntegerRaw;
			}
			else if constexpr (Op == EIntegerCompareOp::Ne)
			{
				return FixedRaw != IntegerRaw;
			}
			else if constexpr (Op == EIntegerCompareOp::Lt)
			{
				return FixedRaw < IntegerRaw;
			}
			else if constexpr (Op == EIntegerCompareOp::Le)
			{
				return FixedRaw <= IntegerRaw;
			}
			else if constexpr (Op == EIntegerCompareOp::Gt)
			{
				return FixedRaw > IntegerRaw;
			}
			else
			{
				return FixedRaw >= IntegerRaw;
			}
		}

		template <EIntegerCompareOp Op>
		FIXEDPOINT_FORCEINLINE constexpr bool ApplyCompareOutOfRangeBelow()
		{
			if constexpr (Op == EIntegerCompareOp::Eq)
			{
				return false;
			}
			else if constexpr (Op == EIntegerCompareOp::Ne)
			{
				return true;
			}
			else if constexpr (Op == EIntegerCompareOp::Lt || Op == EIntegerCompareOp::Le)
			{
				return false;
			}
			else
			{
				return true;
			}
		}

		template <EIntegerCompareOp Op>
		FIXEDPOINT_FORCEINLINE constexpr bool ApplyCompareOutOfRangeAbove()
		{
			if constexpr (Op == EIntegerCompareOp::Eq)
			{
				return false;
			}
			else if constexpr (Op == EIntegerCompareOp::Ne)
			{
				return true;
			}
			else if constexpr (Op == EIntegerCompareOp::Lt || Op == EIntegerCompareOp::Le)
			{
				return true;
			}
			else
			{
				return false;
			}
		}

		template <EIntegerCompareOp Op, std::int32_t FracBits, supported_integer IntType>
		FIXEDPOINT_FORCEINLINE constexpr bool CompareFixedToInteger(const fixed_t<FracBits> FixedValue, const IntType IntegerValue)
		{
			constexpr std::int64_t Scale = fixed_t<FracBits>::scale;
			constexpr std::int64_t MaxIntegerValue = std::numeric_limits<std::int32_t>::max() / Scale;
			constexpr std::int64_t MinIntegerValue = std::numeric_limits<std::int32_t>::min() / Scale;
			const std::int64_t FixedRaw = static_cast<std::int64_t>(FixedValue.raw_value());

			if constexpr (std::signed_integral<std::remove_cvref_t<IntType>>)
			{
				if constexpr (std::same_as<std::remove_cvref_t<IntType>, std::int32_t>)
				{
					if (IntegerValue < MinIntegerValue)
					{
						return ApplyCompareOutOfRangeBelow<Op>();
					}
					if (IntegerValue > MaxIntegerValue)
					{
						return ApplyCompareOutOfRangeAbove<Op>();
					}

					const std::int32_t IntegerRaw = IntegerValue * Scale;
					return ApplyCompareFromRaw32<Op>(FixedValue.raw_value(), IntegerRaw);
				}
				else
				{
					const std::int64_t SignedInteger = static_cast<std::int64_t>(IntegerValue);
					if (SignedInteger < MinIntegerValue)
					{
						return ApplyCompareOutOfRangeBelow<Op>();
					}
					if (SignedInteger > MaxIntegerValue)
					{
						return ApplyCompareOutOfRangeAbove<Op>();
					}

					const std::int64_t IntegerRaw = SignedInteger * Scale;
					return ApplyCompareFromRaw<Op>(FixedRaw, IntegerRaw);
				}
			}
			else
			{
				const std::uint64_t UnsignedInteger = static_cast<std::uint64_t>(IntegerValue);
				if (UnsignedInteger > static_cast<std::uint64_t>(MaxIntegerValue))
				{
					return ApplyCompareOutOfRangeAbove<Op>();
				}

				const std::int64_t IntegerRaw = static_cast<std::int64_t>(UnsignedInteger * static_cast<std::uint64_t>(Scale));
				return ApplyCompareFromRaw<Op>(FixedRaw, IntegerRaw);
			}
		}
	}

	template <std::int32_t ToFracBits, std::int32_t FromFracBits>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<ToFracBits> fixed_cast(const fixed_t<FromFracBits> Value)
	{
		return fixed_t<ToFracBits>::from_raw_unchecked(Private::AlignRawTo<ToFracBits, FromFracBits>(Value.raw_value()));
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr auto operator+(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		constexpr std::int32_t ResultFracBits = (AFracBits < BFracBits) ? AFracBits : BFracBits;
		if constexpr (AFracBits == BFracBits)
		{
			return fixed_t<ResultFracBits>::from_raw_unchecked(Private::WrapAdd(Left.raw_value(), Right.raw_value()));
		}
		else
		{
			const std::int32_t LeftAligned = Private::AlignRawTo<ResultFracBits, AFracBits>(Left.raw_value());
			const std::int32_t RightAligned = Private::AlignRawTo<ResultFracBits, BFracBits>(Right.raw_value());
			return fixed_t<ResultFracBits>::from_raw_unchecked(Private::WrapAdd(LeftAligned, RightAligned));
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<FracBits> operator+(const fixed_t<FracBits> Left, const IntType Right)
	{
		return fixed_t<FracBits>::from_raw_unchecked(Private::WrapAdd(Left.raw_value(), Private::IntegerToScaledRawWrap<FracBits>(Right)));
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<FracBits> operator+(const IntType Left, const fixed_t<FracBits> Right)
	{
		return fixed_t<FracBits>::from_raw_unchecked(Private::WrapAdd(Private::IntegerToScaledRawWrap<FracBits>(Left), Right.raw_value()));
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr auto operator-(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		constexpr std::int32_t ResultFracBits = (AFracBits < BFracBits) ? AFracBits : BFracBits;
		if constexpr (AFracBits == BFracBits)
		{
			return fixed_t<ResultFracBits>::from_raw_unchecked(Private::WrapSub(Left.raw_value(), Right.raw_value()));
		}
		else
		{
			const std::int32_t LeftAligned = Private::AlignRawTo<ResultFracBits, AFracBits>(Left.raw_value());
			const std::int32_t RightAligned = Private::AlignRawTo<ResultFracBits, BFracBits>(Right.raw_value());
			return fixed_t<ResultFracBits>::from_raw_unchecked(Private::WrapSub(LeftAligned, RightAligned));
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<FracBits> operator-(const fixed_t<FracBits> Left, const IntType Right)
	{
		return fixed_t<FracBits>::from_raw_unchecked(Private::WrapSub(Left.raw_value(), Private::IntegerToScaledRawWrap<FracBits>(Right)));
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<FracBits> operator-(const IntType Left, const fixed_t<FracBits> Right)
	{
		return fixed_t<FracBits>::from_raw_unchecked(Private::WrapSub(Private::IntegerToScaledRawWrap<FracBits>(Left), Right.raw_value()));
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr auto operator*(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		constexpr std::int32_t ResultFracBits = (AFracBits < BFracBits) ? AFracBits : BFracBits;
		if constexpr (AFracBits == BFracBits)
		{
			const std::int64_t Product = static_cast<std::int64_t>(Left.raw_value()) * static_cast<std::int64_t>(Right.raw_value());
			const std::int64_t Scaled = Product >> AFracBits;
			return fixed_t<ResultFracBits>::from_raw_unchecked(Private::NarrowToSignedWrap(Scaled));
		}
		else
		{
			constexpr std::int32_t DownScaleBits = AFracBits + BFracBits - ResultFracBits;
			const std::int64_t Product = static_cast<std::int64_t>(Left.raw_value()) * static_cast<std::int64_t>(Right.raw_value());
			const std::int64_t Scaled = Product >> DownScaleBits;
			return fixed_t<ResultFracBits>::from_raw_unchecked(Private::NarrowToSignedWrap(Scaled));
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<FracBits> operator*(const fixed_t<FracBits> Left, const IntType Right)
	{
		return fixed_t<FracBits>::from_raw_unchecked(Private::MultiplyRawByIntegerWrap(Left.raw_value(), Right));
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<FracBits> operator*(const IntType Left, const fixed_t<FracBits> Right)
	{
		return fixed_t<FracBits>::from_raw_unchecked(Private::MultiplyRawByIntegerWrap(Right.raw_value(), Left));
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr auto mul_wide(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		constexpr std::int32_t RawFracBits = AFracBits + BFracBits;
		constexpr std::int32_t ResultFracBits = Private::ClampFracBits(RawFracBits);
		constexpr std::int32_t DownScaleBits = RawFracBits - ResultFracBits;
		std::int64_t Product = static_cast<std::int64_t>(Left.raw_value()) * static_cast<std::int64_t>(Right.raw_value());
		if constexpr (DownScaleBits > 0)
		{
			Product >>= DownScaleBits;
		}
		return fixed_t<ResultFracBits>::from_raw_unchecked(Private::NarrowToSignedWrap(Product));
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr auto operator/(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		return fixed_t<AFracBits>::from_raw_unchecked(
			Private::ApproxDivideRawSameFracAsNumerator<BFracBits>(Left.raw_value(), Right.raw_value()));
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<FracBits> operator/(const fixed_t<FracBits> Left, const IntType Right)
	{
		return fixed_t<FracBits>::from_raw_unchecked(Private::DivideRawByIntegerFast(Left.raw_value(), Right));
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr fixed_t<FracBits> operator/(const IntType Left, const fixed_t<FracBits> Right)
	{
		return fixed_t<FracBits>::from_raw_unchecked(Private::DivideIntegerByRawFast<FracBits>(Left, Right.raw_value()));
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator==(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		if constexpr (AFracBits == BFracBits)
		{
			return Left.raw_value() == Right.raw_value();
		}
		else
		{
			constexpr std::int32_t CompareFracBits = (AFracBits > BFracBits) ? AFracBits : BFracBits;
			return Private::AlignRawForCompareToMax<CompareFracBits, AFracBits>(Left.raw_value()) ==
				Private::AlignRawForCompareToMax<CompareFracBits, BFracBits>(Right.raw_value());
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr bool operator==(const fixed_t<FracBits> Left, const IntType Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Eq>(Left, Right);
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator==(const IntType Left, const fixed_t<FracBits> Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Eq>(Right, Left);
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator!=(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		if constexpr (AFracBits == BFracBits)
		{
			return Left.raw_value() != Right.raw_value();
		}
		else
		{
			constexpr std::int32_t CompareFracBits = (AFracBits > BFracBits) ? AFracBits : BFracBits;
			return Private::AlignRawForCompareToMax<CompareFracBits, AFracBits>(Left.raw_value()) !=
				Private::AlignRawForCompareToMax<CompareFracBits, BFracBits>(Right.raw_value());
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr bool operator!=(const fixed_t<FracBits> Left, const IntType Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Ne>(Left, Right);
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator!=(const IntType Left, const fixed_t<FracBits> Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Ne>(Right, Left);
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator<(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		if constexpr (AFracBits == BFracBits)
		{
			return Left.raw_value() < Right.raw_value();
		}
		else
		{
			constexpr std::int32_t CompareFracBits = (AFracBits > BFracBits) ? AFracBits : BFracBits;
			return Private::AlignRawForCompareToMax<CompareFracBits, AFracBits>(Left.raw_value()) <
				Private::AlignRawForCompareToMax<CompareFracBits, BFracBits>(Right.raw_value());
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr bool operator<(const fixed_t<FracBits> Left, const IntType Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Lt>(Left, Right);
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator<(const IntType Left, const fixed_t<FracBits> Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Gt>(Right, Left);
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator>(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		if constexpr (AFracBits == BFracBits)
		{
			return Left.raw_value() > Right.raw_value();
		}
		else
		{
			constexpr std::int32_t CompareFracBits = (AFracBits > BFracBits) ? AFracBits : BFracBits;
			return Private::AlignRawForCompareToMax<CompareFracBits, AFracBits>(Left.raw_value()) >
				Private::AlignRawForCompareToMax<CompareFracBits, BFracBits>(Right.raw_value());
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr bool operator>(const fixed_t<FracBits> Left, const IntType Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Gt>(Left, Right);
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator>(const IntType Left, const fixed_t<FracBits> Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Lt>(Right, Left);
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator<=(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		if constexpr (AFracBits == BFracBits)
		{
			return Left.raw_value() <= Right.raw_value();
		}
		else
		{
			constexpr std::int32_t CompareFracBits = (AFracBits > BFracBits) ? AFracBits : BFracBits;
			return Private::AlignRawForCompareToMax<CompareFracBits, AFracBits>(Left.raw_value()) <=
				Private::AlignRawForCompareToMax<CompareFracBits, BFracBits>(Right.raw_value());
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr bool operator<=(const fixed_t<FracBits> Left, const IntType Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Le>(Left, Right);
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator<=(const IntType Left, const fixed_t<FracBits> Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Ge>(Right, Left);
	}

	template <std::int32_t AFracBits, std::int32_t BFracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator>=(const fixed_t<AFracBits> Left, const fixed_t<BFracBits> Right)
	{
		if constexpr (AFracBits == BFracBits)
		{
			return Left.raw_value() >= Right.raw_value();
		}
		else
		{
			constexpr std::int32_t CompareFracBits = (AFracBits > BFracBits) ? AFracBits : BFracBits;
			return Private::AlignRawForCompareToMax<CompareFracBits, AFracBits>(Left.raw_value()) >=
				Private::AlignRawForCompareToMax<CompareFracBits, BFracBits>(Right.raw_value());
		}
	}

	template <std::int32_t FracBits, supported_integer IntType>
	FIXEDPOINT_FORCEINLINE constexpr bool operator>=(const fixed_t<FracBits> Left, const IntType Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Ge>(Left, Right);
	}

	template <supported_integer IntType, std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE constexpr bool operator>=(const IntType Left, const fixed_t<FracBits> Right)
	{
		return Private::CompareFixedToInteger<Private::EIntegerCompareOp::Le>(Right, Left);
	}
}
// END FixedPoint/FixedPointOps.h
// BEGIN FixedPoint/FixedPointPrecomputedLutData.h

#include <array>
#include <cstdint>

// Generated by tools/generate_luts.py. Do not edit table values by hand.
// The generator documents the formulas and can verify this file with --check.
namespace FIXEDPOINT_NAMESPACE
{
namespace Private
{
inline constexpr std::array<std::int32_t, 16385> kSinLutRawTrig = {
    0, 102944, 205887, 308831, 411775, 514718, 617662, 720605,
    823548, 926492, 1029435, 1132377, 1235320, 1338263, 1441205, 1544147,
    1647089, 1750031, 1852972, 1955913, 2058854, 2161795, 2264735, 2367675,
    2470614, 2573553, 2676492, 2779430, 2882368, 2985306, 3088243, 3191180,
    3294116, 3397052, 3499987, 3602922, 3705856, 3808789, 3911722, 4014655,
    4117587, 4220518, 4323449, 4426379, 4529308, 4632237, 4735165, 4838092,
    4941019, 5043945, 5146870, 5249794, 5352718, 5455641, 5558563, 5661484,
    5764405, 5867324, 5970243, 6073161, 6176077, 6278993, 6381909, 6484823,
    6587736, 6690648, 6793559, 6896470, 6999379, 7102287, 7205194, 7308100,
    7411005, 7513909, 7616812, 7719714, 7822614, 7925514, 8028412, 8131309,
    8234205, 8337099, 8439993, 8542885, 8645776, 8748666, 8851554, 8954441,
    9057327, 9160211, 9263094, 9365976, 9468856, 9571735, 9674613, 9777489,
    9880364, 9983237, 10086109, 10188979, 10291848, 10394715, 10497581, 10600445,
    10703307, 10806169, 10909028, 11011886, 11114742, 11217597, 11320450, 11423301,
    11526151, 11628998, 11731845, 11834689, 11937532, 12040373, 12143212, 12246050,
    12348885, 12451719, 12554551, 12657381, 12760209, 12863036, 12965860, 13068683,
    13171504, 13274322, 13377139, 13479954, 13582767, 13685578, 13788386, 13891193,
    13993998, 14096801, 14199601, 14302400, 14405196, 14507991, 14610783, 14713573,
    14816361, 14919146, 15021930, 15124711, 15227490, 15330267, 15433041, 15535814,
    15638584, 15741352, 15844117, 15946880, 16049641, 16152399, 16255155, 16357909,
    16460660, 16563409, 16666155, 16768899, 16871640, 16974379, 17077116, 17179849,
    17282581, 17385310, 17488036, 17590760, 17693481, 17796199, 17898915, 18001629,
    18104339, 18207047, 18309753, 18412455, 18515155, 18617852, 18720547, 18823238,
    18925927, 19028613, 19131297, 19233977, 19336655, 19439330, 19542002, 19644671,
    19747337, 19850000, 19952661, 20055318, 20157973, 20260624, 20363273, 20465919,
    20568561, 20671201, 20773837, 20876471, 20979101, 21081728, 21184353, 21286974,
    21389592, 21492206, 21594818, 21697426, 21800032, 21902634, 22005233, 22107828,
    22210421, 22313010, 22415596, 22518178, 22620757, 22723333, 22825906, 22928475,
    23031041, 23133603, 23236162, 23338718, 23441270, 23543819, 23646364, 23748906,
    23851444, 23953979, 24056510, 24159038, 24261562, 24364082, 24466599, 24569113,
    24671623, 24774129, 24876631, 24979130, 25081625, 25184117, 25286605, 25389089,
    25491569, 25594046, 25696519, 25798988, 25901453, 26003914, 26106372, 26208826,
    26311276, 26413722, 26516164, 26618602, 26721037, 26823467, 26925894, 27028316,
    27130735, 27233149, 27335560, 27437966, 27540369, 27642767, 27745162, 27847552,
    27949938, 28052320, 28154698, 28257072, 28359442, 28461807, 28564169, 28666526,
    28768879, 28871227, 28973572, 29075912, 29178248, 29280580, 29382907, 29485230,
    29587548, 29689863, 29792173, 29894478, 29996779, 30099076, 30201368, 30303656,
    30405940, 30508219, 30610493, 30712763, 30815028, 30917289, 31019546, 31121798,
    31224045, 31326287, 31428525, 31530759, 31632988, 31735212, 31837431, 31939646,
    32041856, 32144061, 32246262, 32348458, 32450649, 32552835, 32655017, 32757193,
    32859365, 32961533, 33063695, 33165852, 33268005, 33370152, 33472295, 33574433,
    33676566, 33778694, 33880817, 33982934, 34085047, 34187155, 34289258, 34391356,
    34493449, 34595537, 34697619, 34799697, 34901769, 35003837, 35105899, 35207956,
    35310008, 35412054, 35514096, 35616132, 35718163, 35820188, 35922209, 36024224,
    36126234, 36228238, 36330238, 36432231, 36534220, 36636203, 36738181, 36840153,
    36942120, 37044082, 37146038, 37247988, 37349933, 37451873, 37553807, 37655736,
    37757659, 37859576, 37961488, 38063394, 38165295, 38267190, 38369080, 38470964,
    38572842, 38674714, 38776581, 38878442, 38980298, 39082147, 39183991, 39285829,
    39387662, 39489488, 39591309, 39693124, 39794933, 39896737, 39998534, 40100326,
    40202111, 40303891, 40405665, 40507433, 40609194, 40710950, 40812700, 40914444,
    41016182, 41117914, 41219640, 41321360, 41423073, 41524781, 41626482, 41728178,
    41829867, 41931550, 42033227, 42134898, 42236562, 42338221, 42439873, 42541519,
    42643158, 42744791, 42846419, 42948039, 43049654, 43151262, 43252864, 43354459,
    43456048, 43557631, 43659207, 43760777, 43862340, 43963897, 44065447, 44166991,
    44268529, 44370060, 44471584, 44573102, 44674613, 44776118, 44877616, 44979108,
    45080593, 45182071, 45283543, 45385008, 45486466, 45587918, 45689363, 45790801,
    45892233, 45993657, 46095075, 46196487, 46297891, 46399289, 46500679, 46602063,
    46703440, 46804811, 46906174, 47007530, 47108880, 47210223, 47311558, 47412887,
    47514209, 47615523, 47716831, 47818132, 47919426, 48020712, 48121992, 48223264,
    48324530, 48425788, 48527039, 48628283, 48729520, 48830750, 48931972, 49033188,
    49134396, 49235597, 49336790, 49437977, 49539156, 49640328, 49741492, 49842650,
    49943799, 50044942, 50146077, 50247205, 50348326, 50449439, 50550544, 50651642,
    50752733, 50853816, 50954892, 51055960, 51157021, 51258074, 51359120, 51460158,
    51561189, 51662212, 51763227, 51864235, 51965235, 52066228, 52167213, 52268190,
    52369160, 52470121, 52571075, 52672022, 52772960, 52873891, 52974814, 53075730,
    53176637, 53277537, 53378429, 53479313, 53580189, 53681057, 53781917, 53882770,
    53983614, 54084451, 54185280, 54286100, 54386913, 54487718, 54588514, 54689303,
    54790083, 54890856, 54991620, 55092377, 55193125, 55293865, 55394597, 55495321,
    55596037, 55696744, 55797444, 55898135, 55998818, 56099492, 56200159, 56300817,
    56401467, 56502108, 56602742, 56703367, 56803983, 56904591, 57005191, 57105783,
    57206366, 57306941, 57407507, 57508065, 57608614, 57709155, 57809687, 57910211,
    58010727, 58111233, 58211732, 58312222, 58412703, 58513175, 58613639, 58714095,
    58814541, 58914979, 59015409, 59115830, 59216242, 59316645, 59417039, 59517425,
    59617802, 59718171, 59818530, 59918881, 60019223, 60119556, 60219880, 60320196,
    60420502, 60520800, 60621089, 60721369, 60821640, 60921902, 61022155, 61122399,
    61222634, 61322860, 61423077, 61523285, 61623484, 61723674, 61823854, 61924026,
    62024189, 62124342, 62224486, 62324622, 62424748, 62524865, 62624972, 62725071,
    62825160, 62925240, 63025311, 63125372, 63225424, 63325467, 63425501, 63525525,
    63625540, 63725545, 63825541, 63925528, 64025506, 64125474, 64225432, 64325381,
    64425321, 64525251, 64625172, 64725083, 64824984, 64924876, 65024759, 65124632,
    65224495, 65324349, 65424193, 65524028, 65623853, 65723668, 65823474, 65923270,
    66023056, 66122833, 66222599, 66322357, 66422104, 66521841, 66621569, 66721287,
    66820995, 66920694, 67020382, 67120061, 67219730, 67319388, 67419037, 67518677,
    67618306, 67717925, 67817534, 67917133, 68016723, 68116302, 68215871, 68315430,
    68414980, 68514519, 68614048, 68713567, 68813075, 68912574, 69012063, 69111541,
    69211009, 69310468, 69409915, 69509353, 69608781, 69708198, 69807605, 69907002,
    70006388, 70105764, 70205130, 70304485, 70403831, 70503165, 70602490, 70701804,
    70801108, 70900401, 70999684, 71098956, 71198218, 71297469, 71396710, 71495941,
    71595161, 71694370, 71793569, 71892757, 71991935, 72091102, 72190259, 72289405,
    72388540, 72487665, 72586779, 72685882, 72784975, 72884056, 72983128, 73082188,
    73181238, 73280277, 73379305, 73478322, 73577329, 73676325, 73775310, 73874284,
    73973247, 74072199, 74171141, 74270071, 74368991, 74467900, 74566797, 74665684,
    74764560, 74863425, 74962278, 75061121, 75159953, 75258773, 75357583, 75456382,
    75555169, 75653945, 75752710, 75851464, 75950207, 76048939, 76147660, 76246369,
    76345067, 76443754, 76542429, 76641094, 76739747, 76838389, 76937019, 77035638,
    77134246, 77232843, 77331428, 77430002, 77528564, 77627115, 77725655, 77824183,
    77922700, 78021205, 78119699, 78218181, 78316652, 78415111, 78513559, 78611995,
    78710420, 78808833, 78907234, 79005624, 79104002, 79202369, 79300724, 79399067,
    79497399, 79595719, 79694027, 79792323, 79890608, 79988881, 80087142, 80185392,
    80283630, 80381855, 80480069, 80578272, 80676462, 80774641, 80872807, 80970962,
    81069105, 81167236, 81265355, 81363462, 81461557, 81559640, 81657711, 81755770,
    81853817, 81951852, 82049875, 82147886, 82245884, 82343871, 82441846, 82539808,
    82637759, 82735697, 82833623, 82931536, 83029438, 83127328, 83225205, 83323070,
    83420922, 83518763, 83616591, 83714407, 83812210, 83910002, 84007780, 84105547,
    84203301, 84301043, 84398772, 84496489, 84594194, 84691886, 84789565, 84887232,
    84984887, 85082529, 85180159, 85277776, 85375381, 85472973, 85570552, 85668119,
    85765673, 85863215, 85960744, 86058260, 86155764, 86253255, 86350734, 86448199,
    86545652, 86643093, 86740520, 86837935, 86935337, 87032726, 87130102, 87227466,
    87324817, 87422155, 87519480, 87616792, 87714091, 87811377, 87908651, 88005911,
    88103159, 88200394, 88297615, 88394824, 88492020, 88589202, 88686372, 88783529,
    88880672, 88977803, 89074920, 89172024, 89269115, 89366194, 89463258, 89560310,
    89657349, 89754374, 89851386, 89948385, 90045371, 90142344, 90239303, 90336249,
    90433181, 90530101, 90627007, 90723900, 90820779, 90917645, 91014498, 91111337,
    91208163, 91304975, 91401774, 91498560, 91595332, 91692091, 91788836, 91885568,
    91982286, 92078991, 92175682, 92272359, 92369023, 92465674, 92562310, 92658934,
    92755543, 92852139, 92948721, 93045290, 93141845, 93238386, 93334914, 93431427,
    93527927, 93624414, 93720886, 93817345, 93913790, 94010221, 94106638, 94203042,
    94299431, 94395807, 94492169, 94588517, 94684851, 94781171, 94877477, 94973769,
    95070047, 95166312, 95262562, 95358798, 95455020, 95551229, 95647423, 95743603,
    95839769, 95935921, 96032059, 96128182, 96224292, 96320387, 96416468, 96512535,
    96608588, 96704627, 96800651, 96896661, 96992657, 97088639, 97184606, 97280560,
    97376498, 97472423, 97568333, 97664229, 97760110, 97855977, 97951830, 98047668,
    98143492, 98239301, 98335096, 98430877, 98526643, 98622394, 98718131, 98813854,
    98909562, 99005255, 99100934, 99196598, 99292248, 99387883, 99483503, 99579109,
    99674700, 99770277, 99865839, 99961386, 100056918, 100152436, 100247939, 100343427,
    100438901, 100534360, 100629804, 100725233, 100820647, 100916047, 101011431, 101106801,
    101202156, 101297496, 101392821, 101488132, 101583427, 101678707, 101773973, 101869223,
    101964459, 102059679, 102154885, 102250075, 102345251, 102440411, 102535556, 102630687,
    102725802, 102820902, 102915987, 103011056, 103106111, 103201150, 103296175, 103391184,
    103486178, 103581156, 103676120, 103771068, 103866001, 103960919, 104055821, 104150708,
    104245580, 104340436, 104435277, 104530103, 104624913, 104719708, 104814488, 104909252,
    105004000, 105098734, 105193452, 105288154, 105382841, 105477512, 105572168, 105666808,
    105761433, 105856042, 105950636, 106045214, 106139776, 106234323, 106328854, 106423370,
    106517870, 106612354, 106706823, 106801276, 106895713, 106990134, 107084540, 107178930,
    107273304, 107367663, 107462005, 107556332, 107650643, 107744939, 107839218, 107933481,
    108027729, 108121961, 108216177, 108310377, 108404561, 108498729, 108592881, 108687017,
    108781137, 108875241, 108969329, 109063401, 109157457, 109251497, 109345521, 109439529,
    109533521, 109627497, 109721456, 109815400, 109909327, 110003238, 110097133, 110191011,
    110284874, 110378720, 110472550, 110566364, 110660162, 110753943, 110847708, 110941457,
    111035189, 111128905, 111222605, 111316288, 111409955, 111503606, 111597240, 111690858,
    111784459, 111878044, 111971612, 112065164, 112158700, 112252219, 112345721, 112439207,
    112532677, 112626129, 112719566, 112812986, 112906389, 112999775, 113093145, 113186498,
    113279835, 113373155, 113466458, 113559745, 113653015, 113746268, 113839505, 113932724,
    114025927, 114119114, 114212283, 114305436, 114398572, 114491691, 114584793, 114677878,
    114770946, 114863998, 114957033, 115050050, 115143051, 115236035, 115329002, 115421952,
    115514885, 115607801, 115700700, 115793582, 115886447, 115979295, 116072126, 116164940,
    116257737, 116350516, 116443279, 116536024, 116628753, 116721464, 116814158, 116906834,
    116999494, 117092136, 117184762, 117277369, 117369960, 117462533, 117555090, 117647628,
    117740150, 117832654, 117925141, 118017611, 118110063, 118202498, 118294915, 118387315,
    118479698, 118572063, 118664411, 118756741, 118849054, 118941349, 119033627, 119125888,
    119218130, 119310356, 119402563, 119494754, 119586926, 119679081, 119771219, 119863339,
    119955441, 120047525, 120139592, 120231642, 120323673, 120415687, 120507683, 120599662,
    120691622, 120783565, 120875490, 120967398, 121059287, 121151159, 121243013, 121334849,
    121426668, 121518468, 121610251, 121702015, 121793762, 121885491, 121977202, 122068895,
    122160570, 122252227, 122343866, 122435488, 122527091, 122618676, 122710243, 122801792,
    122893323, 122984836, 123076331, 123167807, 123259266, 123350706, 123442129, 123533533,
    123624919, 123716287, 123807636, 123898968, 123990281, 124081576, 124172853, 124264111,
    124355351, 124446573, 124537777, 124628962, 124720129, 124811278, 124902408, 124993520,
    125084613, 125175688, 125266745, 125357783, 125448803, 125539804, 125630787, 125721752,
    125812698, 125903625, 125994534, 126085424, 126176296, 126267150, 126357984, 126448800,
    126539598, 126630377, 126721137, 126811879, 126902602, 126993306, 127083992, 127174659,
    127265307, 127355937, 127446548, 127537140, 127627713, 127718268, 127808804, 127899321,
    127989819, 128080298, 128170759, 128261200, 128351623, 128442027, 128532412, 128622778,
    128713125, 128803454, 128893763, 128984054, 129074325, 129164577, 129254811, 129345025,
    129435221, 129525397, 129615554, 129705693, 129795812, 129885912, 129975993, 130066055,
    130156098, 130246121, 130336126, 130426111, 130516077, 130606024, 130695952, 130785860,
    130875750, 130965620, 131055470, 131145302, 131235114, 131324907, 131414680, 131504435,
    131594170, 131683885, 131773581, 131863258, 131952916, 132042554, 132132172, 132221771,
    132311351, 132400911, 132490452, 132579973, 132669475, 132758957, 132848420, 132937863,
    133027287, 133116691, 133206076, 133295441, 133384786, 133474112, 133563418, 133652704,
    133741971, 133831218, 133920446, 134009653, 134098841, 134188010, 134277158, 134366287,
    134455396, 134544485, 134633555, 134722605, 134811634, 134900645, 134989635, 135078605,
    135167556, 135256486, 135345397, 135434288, 135523159, 135612010, 135700841, 135789652,
    135878443, 135967214, 136055965, 136144696, 136233407, 136322098, 136410770, 136499420,
    136588051, 136676662, 136765253, 136853823, 136942374, 137030904, 137119414, 137207904,
    137296374, 137384824, 137473253, 137561662, 137650051, 137738420, 137826768, 137915097,
    138003405, 138091692, 138179959, 138268206, 138356433, 138444639, 138532825, 138620991,
    138709136, 138797261, 138885365, 138973449, 139061513, 139149556, 139237578, 139325580,
    139413562, 139501523, 139589464, 139677384, 139765283, 139853162, 139941021, 140028859,
    140116676, 140204472, 140292248, 140380004, 140467738, 140555453, 140643146, 140730819,
    140818471, 140906102, 140993713, 141081302, 141168872, 141256420, 141343947, 141431454,
    141518940, 141606405, 141693850, 141781273, 141868676, 141956058, 142043418, 142130758,
    142218078, 142305376, 142392653, 142479909, 142567145, 142654359, 142741553, 142828725,
    142915876, 143003007, 143090116, 143177205, 143264272, 143351318, 143438343, 143525347,
    143612330, 143699292, 143786233, 143873152, 143960050, 144046928, 144133784, 144220618,
    144307432, 144394224, 144480995, 144567745, 144654474, 144741181, 144827867, 144914532,
    145001176, 145087798, 145174399, 145260978, 145347536, 145434073, 145520588, 145607082,
    145693554, 145780005, 145866435, 145952843, 146039230, 146125595, 146211939, 146298261,
    146384562, 146470841, 146557099, 146643335, 146729549, 146815742, 146901914, 146988063,
    147074192, 147160298, 147246383, 147332446, 147418488, 147504508, 147590506, 147676482,
    147762437, 147848370, 147934281, 148020171, 148106039, 148191884, 148277709, 148363511,
    148449292, 148535050, 148620787, 148706502, 148792195, 148877867, 148963516, 149049143,
    149134749, 149220332, 149305894, 149391434, 149476952, 149562447, 149647921, 149733373,
    149818802, 149904210, 149989596, 150074959, 150160301, 150245620, 150330918, 150416193,
    150501446, 150586677, 150671886, 150757072, 150842237, 150927379, 151012499, 151097597,
    151182673, 151267726, 151352757, 151437766, 151522753, 151607717, 151692659, 151777579,
    151862477, 151947352, 152032204, 152117035, 152201843, 152286629, 152371392, 152456133,
    152540851, 152625547, 152710221, 152794872, 152879500, 152964106, 153048690, 153133251,
    153217790, 153302306, 153386799, 153471270, 153555719, 153640145, 153724548, 153808928,
    153893286, 153977622, 154061934, 154146224, 154230492, 154314737, 154398959, 154483158,
    154567334, 154651488, 154735619, 154819728, 154903813, 154987876, 155071916, 155155933,
    155239928, 155323899, 155407848, 155491774, 155575677, 155659557, 155743414, 155827248,
    155911060, 155994848, 156078614, 156162356, 156246076, 156329772, 156413446, 156497097,
    156580724, 156664329, 156747910, 156831469, 156915004, 156998517, 157082006, 157165472,
    157248915, 157332335, 157415732, 157499105, 157582456, 157665783, 157749087, 157832368,
    157915626, 157998860, 158082071, 158165259, 158248424, 158331565, 158414684, 158497778,
    158580850, 158663898, 158746923, 158829925, 158912903, 158995858, 159078789, 159161697,
    159244582, 159327443, 159410281, 159493095, 159575886, 159658653, 159741397, 159824118,
    159906814, 159989488, 160072138, 160154764, 160237367, 160319946, 160402502, 160485034,
    160567542, 160650027, 160732488, 160814926, 160897340, 160979730, 161062096, 161144439,
    161226759, 161309054, 161391326, 161473574, 161555798, 161637999, 161720175, 161802328,
    161884457, 161966563, 162048644, 162130702, 162212736, 162294746, 162376732, 162458694,
    162540633, 162622547, 162704437, 162786304, 162868147, 162949965, 163031760, 163113531,
    163195278, 163277001, 163358699, 163440374, 163522025, 163603651, 163685254, 163766833,
    163848387, 163929917, 164011424, 164092906, 164174364, 164255797, 164337207, 164418593,
    164499954, 164581291, 164662604, 164743893, 164825157, 164906397, 164987613, 165068805,
    165149973, 165231116, 165312235, 165393329, 165474399, 165555445, 165636467, 165717464,
    165798437, 165879385, 165960309, 166041209, 166122084, 166202935, 166283761, 166364563,
    166445340, 166526093, 166606822, 166687526, 166768205, 166848860, 166929490, 167010096,
    167090677, 167171234, 167251766, 167332274, 167412756, 167493215, 167573648, 167654057,
    167734442, 167814801, 167895136, 167975447, 168055732, 168135993, 168216229, 168296440,
    168376627, 168456789, 168536926, 168617038, 168697126, 168777189, 168857227, 168937240,
    169017228, 169097191, 169177130, 169257043, 169336932, 169416796, 169496635, 169576449,
    169656238, 169736002, 169815741, 169895455, 169975144, 170054808, 170134447, 170214061,
    170293651, 170373215, 170452754, 170532267, 170611756, 170691220, 170770659, 170850072,
    170929461, 171008824, 171088162, 171167475, 171246763, 171326025, 171405263, 171484475,
    171563662, 171642824, 171721960, 171801071, 171880157, 171959218, 172038253, 172117263,
    172196248, 172275208, 172354142, 172433051, 172511934, 172590792, 172669625, 172748432,
    172827214, 172905970, 172984701, 173063407, 173142087, 173220742, 173299371, 173377975,
    173456553, 173535105, 173613633, 173692134, 173770610, 173849061, 173927486, 174005885,
    174084259, 174162607, 174240930, 174319227, 174397498, 174475744, 174553964, 174632158,
    174710327, 174788470, 174866587, 174944678, 175022744, 175100784, 175178799, 175256787,
    175334750, 175412687, 175490598, 175568484, 175646343, 175724177, 175801985, 175879767,
    175957523, 176035253, 176112958, 176190636, 176268289, 176345915, 176423516, 176501091,
    176578640, 176656163, 176733659, 176811130, 176888575, 176965994, 177043387, 177120754,
    177198094, 177275409, 177352698, 177429960, 177507197, 177584407, 177661591, 177738749,
    177815881, 177892987, 177970067, 178047120, 178124148, 178201149, 178278123, 178355072,
    178431995, 178508891, 178585761, 178662604, 178739422, 178816213, 178892978, 178969716,
    179046428, 179123114, 179199774, 179276407, 179353014, 179429594, 179506148, 179582676,
    179659177, 179735652, 179812100, 179888522, 179964917, 180041286, 180117629, 180193945,
    180270234, 180346497, 180422734, 180498944, 180575127, 180651284, 180727414, 180803518,
    180879595, 180955645, 181031669, 181107667, 181183637, 181259581, 181335499, 181411389,
    181487253, 181563090, 181638901, 181714685, 181790442, 181866172, 181941876, 182017553,
    182093203, 182168827, 182244423, 182319993, 182395536, 182471052, 182546541, 182622004,
    182697439, 182772848, 182848230, 182923585, 182998913, 183074214, 183149488, 183224735,
    183299956, 183375149, 183450315, 183525455, 183600567, 183675653, 183750711, 183825742,
    183900747, 183975724, 184050674, 184125597, 184200494, 184275363, 184350204, 184425019,
    184499807, 184574567, 184649301, 184724007, 184798686, 184873338, 184947963, 185022560,
    185097131, 185171674, 185246189, 185320678, 185395139, 185469573, 185543980, 185618360,
    185692712, 185767037, 185841334, 185915605, 185989848, 186064063, 186138251, 186212412,
    186286546, 186360652, 186434730, 186508781, 186582805, 186656802, 186730770, 186804712,
    186878626, 186952512, 187026371, 187100203, 187174007, 187247783, 187321532, 187395253,
    187468947, 187542613, 187616252, 187689863, 187763446, 187837002, 187910530, 187984031,
    188057504, 188130949, 188204366, 188277756, 188351119, 188424453, 188497760, 188571039,
    188644290, 188717514, 188790710, 188863878, 188937018, 189010131, 189083215, 189156272,
    189229301, 189302303, 189375276, 189448222, 189521139, 189594029, 189666891, 189739725,
    189812531, 189885309, 189958060, 190030782, 190103477, 190176143, 190248782, 190321392,
    190393975, 190466529, 190539056, 190611554, 190684025, 190756467, 190828881, 190901268,
    190973626, 191045956, 191118258, 191190532, 191262778, 191334995, 191407185, 191479346,
    191551480, 191623585, 191695662, 191767710, 191839731, 191911723, 191983687, 192055623,
    192127530, 192199410, 192271261, 192343084, 192414878, 192486644, 192558382, 192630092,
    192701773, 192773426, 192845050, 192916646, 192988214, 193059754, 193131265, 193202747,
    193274202, 193345627, 193417025, 193488394, 193559734, 193631046, 193702329, 193773585,
    193844811, 193916009, 193987179, 194058319, 194129432, 194200516, 194271571, 194342598,
    194413596, 194484566, 194555506, 194626419, 194697303, 194768158, 194838984, 194909782,
    194980551, 195051291, 195122003, 195192686, 195263341, 195333966, 195404563, 195475131,
    195545671, 195616182, 195686663, 195757117, 195827541, 195897936, 195968303, 196038641,
    196108950, 196179230, 196249482, 196319704, 196389898, 196460063, 196530198, 196600305,
    196670384, 196740433, 196810453, 196880444, 196950406, 197020340, 197090244, 197160119,
    197229966, 197299783, 197369571, 197439331, 197509061, 197578762, 197648435, 197718078,
    197787692, 197857277, 197926832, 197996359, 198065857, 198135325, 198204765, 198274175,
    198343556, 198412908, 198482230, 198551524, 198620788, 198690023, 198759229, 198828406,
    198897553, 198966671, 199035760, 199104820, 199173850, 199242851, 199311823, 199380765,
    199449678, 199518562, 199587417, 199656242, 199725037, 199793804, 199862541, 199931248,
    199999926, 200068575, 200137194, 200205784, 200274345, 200342876, 200411377, 200479849,
    200548292, 200616705, 200685088, 200753443, 200821767, 200890062, 200958327, 201026563,
    201094770, 201162946, 201231094, 201299211, 201367299, 201435357, 201503386, 201571385,
    201639355, 201707295, 201775205, 201843085, 201910936, 201978757, 202046548, 202114310,
    202182042, 202249744, 202317416, 202385059, 202452672, 202520255, 202587809, 202655332,
    202722826, 202790290, 202857724, 202925128, 202992503, 203059847, 203127162, 203194447,
    203261702, 203328927, 203396122, 203463288, 203530423, 203597528, 203664604, 203731649,
    203798665, 203865650, 203932606, 203999532, 204066427, 204133293, 204200128, 204266934,
    204333709, 204400455, 204467170, 204533856, 204600511, 204667136, 204733731, 204800296,
    204866831, 204933335, 204999810, 205066254, 205132669, 205199053, 205265407, 205331730,
    205398024, 205464287, 205530520, 205596723, 205662896, 205729038, 205795150, 205861232,
    205927284, 205993305, 206059296, 206125257, 206191187, 206257087, 206322957, 206388796,
    206454605, 206520384, 206586132, 206651850, 206717538, 206783195, 206848821, 206914418,
    206979983, 207045519, 207111024, 207176498, 207241942, 207307356, 207372739, 207438091,
    207503414, 207568705, 207633966, 207699197, 207764396, 207829566, 207894705, 207959813,
    208024891, 208089938, 208154954, 208219940, 208284895, 208349820, 208414714, 208479577,
    208544410, 208609212, 208673983, 208738723, 208803433, 208868112, 208932761, 208997379,
    209061966, 209126522, 209191047, 209255542, 209320006, 209384439, 209448842, 209513213,
    209577554, 209641864, 209706143, 209770391, 209834609, 209898795, 209962951, 210027076,
    210091170, 210155233, 210219265, 210283266, 210347236, 210411176, 210475084, 210538961,
    210602808, 210666623, 210730408, 210794161, 210857884, 210921575, 210985236, 211048865,
    211112464, 211176031, 211239568, 211303073, 211366547, 211429990, 211493402, 211556783,
    211620133, 211683451, 211746739, 211809995, 211873221, 211936415, 211999578, 212062709,
    212125810, 212188879, 212251917, 212314924, 212377900, 212440844, 212503758, 212566640,
    212629490, 212692310, 212755098, 212817855, 212880580, 212943275, 213005937, 213068569,
    213131169, 213193738, 213256276, 213318782, 213381257, 213443700, 213506112, 213568493,
    213630842, 213693160, 213755447, 213817702, 213879925, 213942117, 214004278, 214066407,
    214128505, 214190571, 214252605, 214314609, 214376580, 214438520, 214500429, 214562306,
    214624151, 214685965, 214747748, 214809498, 214871218, 214932905, 214994561, 215056185,
    215117778, 215179339, 215240869, 215302366, 215363832, 215425267, 215486670, 215548041,
    215609380, 215670688, 215731964, 215793208, 215854420, 215915601, 215976750, 216037867,
    216098952, 216160006, 216221028, 216282018, 216342976, 216403903, 216464797, 216525660,
    216586491, 216647290, 216708057, 216768793, 216829496, 216890168, 216950807, 217011415,
    217071991, 217132535, 217193047, 217253527, 217313975, 217374391, 217434775, 217495127,
    217555448, 217615736, 217675992, 217736216, 217796408, 217856568, 217916697, 217976793,
    218036857, 218096889, 218156888, 218216856, 218276792, 218336695, 218396567, 218456406,
    218516213, 218575988, 218635731, 218695442, 218755121, 218814767, 218874381, 218933964,
    218993513, 219053031, 219112516, 219171970, 219231391, 219290779, 219350136, 219409460,
    219468752, 219528012, 219587239, 219646434, 219705597, 219764728, 219823826, 219882892,
    219941925, 220000926, 220059895, 220118832, 220177736, 220236607, 220295447, 220354254,
    220413028, 220471770, 220530480, 220589157, 220647802, 220706414, 220764994, 220823541,
    220882056, 220940539, 220998989, 221057406, 221115791, 221174143, 221232463, 221290751,
    221349006, 221407228, 221465417, 221523575, 221581699, 221639791, 221697850, 221755877,
    221813871, 221871833, 221929762, 221987658, 222045522, 222103353, 222161151, 222218916,
    222276649, 222334350, 222392017, 222449652, 222507254, 222564823, 222622360, 222679864,
    222737335, 222794774, 222852179, 222909552, 222966892, 223024199, 223081474, 223138716,
    223195925, 223253101, 223310244, 223367354, 223424432, 223481476, 223538488, 223595467,
    223652413, 223709326, 223766206, 223823054, 223879868, 223936650, 223993398, 224050114,
    224106797, 224163446, 224220063, 224276647, 224333198, 224389715, 224446200, 224502652,
    224559071, 224615456, 224671809, 224728129, 224784415, 224840669, 224896889, 224953077,
    225009231, 225065352, 225121440, 225177495, 225233517, 225289506, 225345462, 225401384,
    225457274, 225513130, 225568953, 225624743, 225680499, 225736223, 225791913, 225847570,
    225903194, 225958785, 226014342, 226069866, 226125357, 226180815, 226236239, 226291630,
    226346988, 226402313, 226457604, 226512862, 226568087, 226623278, 226678436, 226733561,
    226788652, 226843710, 226898735, 226953726, 227008684, 227063608, 227118499, 227173357,
    227228181, 227282972, 227337729, 227392453, 227447144, 227501801, 227556425, 227611015,
    227665572, 227720095, 227774584, 227829041, 227883463, 227937853, 227992208, 228046530,
    228100819, 228155074, 228209296, 228263483, 228317638, 228371759, 228425846, 228479899,
    228533919, 228587906, 228641859, 228695778, 228749663, 228803515, 228857333, 228911118,
    228964869, 229018586, 229072270, 229125920, 229179536, 229233118, 229286667, 229340182,
    229393663, 229447111, 229500525, 229553905, 229607251, 229660564, 229713842, 229767087,
    229820298, 229873476, 229926619, 229979729, 230032805, 230085847, 230138856, 230191830,
    230244771, 230297677, 230350550, 230403389, 230456194, 230508965, 230561703, 230614406,
    230667075, 230719711, 230772313, 230824880, 230877414, 230929914, 230982380, 231034811,
    231087209, 231139573, 231191903, 231244199, 231296461, 231348689, 231400882, 231453042,
    231505168, 231557260, 231609317, 231661341, 231713330, 231765286, 231817207, 231869094,
    231920948, 231972767, 232024552, 232076302, 232128019, 232179702, 232231350, 232282964,
    232334544, 232386090, 232437602, 232489080, 232540523, 232591932, 232643307, 232694648,
    232745954, 232797227, 232848465, 232899668, 232950838, 233001973, 233053074, 233104141,
    233155174, 233206172, 233257136, 233308065, 233358960, 233409821, 233460648, 233511440,
    233562198, 233612922, 233663611, 233714266, 233764886, 233815473, 233866024, 233916542,
    233967025, 234017473, 234067887, 234118267, 234168612, 234218923, 234269199, 234319441,
    234369649, 234419822, 234469960, 234520064, 234570134, 234620169, 234670169, 234720135,
    234770067, 234819964, 234869826, 234919654, 234969447, 235019206, 235068930, 235118620,
    235168275, 235217896, 235267482, 235317033, 235366550, 235416032, 235465479, 235514892,
    235564270, 235613614, 235662923, 235712197, 235761436, 235810641, 235859811, 235908947,
    235958048, 236007114, 236056145, 236105142, 236154104, 236203031, 236251924, 236300782,
    236349605, 236398393, 236447146, 236495865, 236544549, 236593198, 236641812, 236690392,
    236738937, 236787447, 236835922, 236884362, 236932767, 236981138, 237029474, 237077775,
    237126041, 237174272, 237222468, 237270629, 237318756, 237366847, 237414904, 237462926,
    237510913, 237558864, 237606781, 237654663, 237702510, 237750323, 237798100, 237845842,
    237893549, 237941221, 237988858, 238036461, 238084028, 238131560, 238179057, 238226519,
    238273946, 238321338, 238368695, 238416017, 238463304, 238510556, 238557773, 238604954,
    238652101, 238699212, 238746289, 238793330, 238840336, 238887307, 238934243, 238981144,
    239028009, 239074839, 239121635, 239168395, 239215120, 239261809, 239308464, 239355083,
    239401668, 239448216, 239494730, 239541209, 239587652, 239634060, 239680433, 239726770,
    239773073, 239819340, 239865571, 239911768, 239957929, 240004055, 240050146, 240096201,
    240142221, 240188206, 240234155, 240280069, 240325948, 240371791, 240417599, 240463372,
    240509109, 240554811, 240600477, 240646108, 240691704, 240737264, 240782789, 240828279,
    240873733, 240919152, 240964535, 241009883, 241055195, 241100472, 241145713, 241190919,
    241236090, 241281225, 241326325, 241371389, 241416417, 241461410, 241506368, 241551290,
    241596176, 241641027, 241685843, 241730623, 241775367, 241820076, 241864749, 241909387,
    241953989, 241998555, 242043086, 242087581, 242132041, 242176465, 242220854, 242265207,
    242309524, 242353805, 242398051, 242442262, 242486436, 242530575, 242574679, 242618746,
    242662778, 242706774, 242750735, 242794660, 242838549, 242882402, 242926220, 242970002,
    243013748, 243057459, 243101134, 243144773, 243188376, 243231944, 243275475, 243318971,
    243362431, 243405856, 243449244, 243492597, 243535914, 243579195, 243622441, 243665650,
    243708824, 243751961, 243795063, 243838130, 243881160, 243924154, 243967113, 244010035,
    244052922, 244095773, 244138588, 244181367, 244224110, 244266817, 244309489, 244352124,
    244394723, 244437287, 244479814, 244522306, 244564762, 244607181, 244649565, 244691913,
    244734224, 244776500, 244818740, 244860944, 244903111, 244945243, 244987339, 245029398,
    245071422, 245113409, 245155361, 245197276, 245239156, 245280999, 245322806, 245364578,
    245406313, 245448012, 245489675, 245531301, 245572892, 245614447, 245655965, 245697447,
    245738894, 245780304, 245821677, 245863015, 245904317, 245945582, 245986811, 246028005,
    246069161, 246110282, 246151367, 246192415, 246233427, 246274403, 246315343, 246356246,
    246397113, 246437944, 246478739, 246519497, 246560220, 246600906, 246641555, 246682169,
    246722746, 246763287, 246803791, 246844260, 246884692, 246925087, 246965447, 247005770,
    247046056, 247086307, 247126521, 247166698, 247206840, 247246945, 247287013, 247327045,
    247367041, 247407001, 247446924, 247486811, 247526661, 247566475, 247606252, 247645993,
    247685698, 247725366, 247764998, 247804594, 247844152, 247883675, 247923161, 247962611,
    248002024, 248041400, 248080740, 248120044, 248159311, 248198542, 248237736, 248276894,
    248316015, 248355099, 248394147, 248433159, 248472134, 248511073, 248549974, 248588840,
    248627669, 248666461, 248705217, 248743936, 248782618, 248821264, 248859874, 248898446,
    248936982, 248975482, 249013945, 249052371, 249090761, 249129114, 249167430, 249205710,
    249243953, 249282160, 249320329, 249358462, 249396559, 249434619, 249472642, 249510628,
    249548578, 249586491, 249624367, 249662207, 249700009, 249737776, 249775505, 249813198,
    249850854, 249888473, 249926055, 249963601, 250001110, 250038582, 250076017, 250113416,
    250150778, 250188103, 250225391, 250262642, 250299857, 250337035, 250374176, 250411280,
    250448347, 250485378, 250522372, 250559328, 250596248, 250633132, 250669978, 250706787,
    250743560, 250780295, 250816994, 250853656, 250890281, 250926869, 250963420, 250999935,
    251036412, 251072852, 251109256, 251145622, 251181952, 251218245, 251254501, 251290719,
    251326901, 251363046, 251399154, 251435225, 251471259, 251507256, 251543216, 251579139,
    251615025, 251650874, 251686686, 251722461, 251758199, 251793900, 251829564, 251865191,
    251900781, 251936333, 251971849, 252007328, 252042769, 252078174, 252113541, 252148872,
    252184165, 252219421, 252254640, 252289822, 252324967, 252360075, 252395146, 252430179,
    252465176, 252500135, 252535057, 252569943, 252604790, 252639601, 252674375, 252709111,
    252743810, 252778473, 252813098, 252847685, 252882236, 252916749, 252951225, 252985664,
    253020066, 253054431, 253088758, 253123048, 253157301, 253191517, 253225695, 253259836,
    253293940, 253328007, 253362036, 253396028, 253429983, 253463901, 253497781, 253531624,
    253565430, 253599199, 253632930, 253666624, 253700280, 253733900, 253767482, 253801026,
    253834534, 253868004, 253901436, 253934832, 253968189, 254001510, 254034793, 254068039,
    254101248, 254134419, 254167553, 254200649, 254233708, 254266730, 254299714, 254332661,
    254365570, 254398442, 254431277, 254464074, 254496834, 254529556, 254562241, 254594888,
    254627499, 254660071, 254692606, 254725104, 254757564, 254789987, 254822372, 254854720,
    254887030, 254919303, 254951538, 254983736, 255015896, 255048019, 255080105, 255112152,
    255144163, 255176135, 255208071, 255239968, 255271829, 255303651, 255335436, 255367184,
    255398894, 255430566, 255462201, 255493798, 255525358, 255556880, 255588365, 255619811,
    255651221, 255682593, 255713927, 255745223, 255776482, 255807703, 255838887, 255870033,
    255901142, 255932212, 255963246, 255994241, 256025199, 256056119, 256087002, 256117847,
    256148654, 256179423, 256210155, 256240849, 256271506, 256302125, 256332706, 256363249,
    256393755, 256424223, 256454653, 256485046, 256515401, 256545718, 256575997, 256606239,
    256636443, 256666609, 256696738, 256726828, 256756881, 256786896, 256816874, 256846814,
    256876715, 256906579, 256936406, 256966194, 256995945, 257025658, 257055333, 257084970,
    257114570, 257144132, 257173656, 257203142, 257232590, 257262000, 257291373, 257320708,
    257350004, 257379263, 257408485, 257437668, 257466813, 257495921, 257524991, 257554023,
    257583017, 257611973, 257640891, 257669771, 257698614, 257727418, 257756185, 257784914,
    257813604, 257842257, 257870872, 257899449, 257927988, 257956490, 257984953, 258013378,
    258041766, 258070115, 258098426, 258126700, 258154935, 258183133, 258211293, 258239414,
    258267498, 258295544, 258323551, 258351521, 258379453, 258407346, 258435202, 258463020,
    258490799, 258518541, 258546245, 258573910, 258601538, 258629127, 258656679, 258684192,
    258711668, 258739105, 258766504, 258793866, 258821189, 258848474, 258875721, 258902930,
    258930101, 258957234, 258984329, 259011385, 259038404, 259065384, 259092327, 259119231,
    259146097, 259172925, 259199715, 259226467, 259253181, 259279856, 259306494, 259333093,
    259359654, 259386177, 259412662, 259439109, 259465517, 259491888, 259518220, 259544514,
    259570770, 259596988, 259623167, 259649309, 259675412, 259701477, 259727504, 259753492,
    259779443, 259805355, 259831229, 259857065, 259882862, 259908621, 259934342, 259960025,
    259985670, 260011276, 260036845, 260062375, 260087866, 260113320, 260138735, 260164112,
    260189450, 260214751, 260240013, 260265237, 260290422, 260315570, 260340679, 260365749,
    260390782, 260415776, 260440732, 260465649, 260490529, 260515369, 260540172, 260564936,
    260589662, 260614350, 260638999, 260663610, 260688183, 260712717, 260737213, 260761671,
    260786090, 260810471, 260834813, 260859118, 260883383, 260907611, 260931800, 260955951,
    260980063, 261004137, 261028173, 261052170, 261076129, 261100049, 261123931, 261147775,
    261171580, 261195347, 261219075, 261242765, 261266416, 261290029, 261313604, 261337140,
    261360638, 261384098, 261407518, 261430901, 261454245, 261477551, 261500818, 261524046,
    261547237, 261570388, 261593502, 261616576, 261639613, 261662610, 261685570, 261708491,
    261731373, 261754217, 261777022, 261799789, 261822518, 261845208, 261867859, 261890472,
    261913046, 261935582, 261958079, 261980538, 262002958, 262025340, 262047683, 262069988,
    262092254, 262114482, 262136671, 262158821, 262180933, 262203006, 262225041, 262247037,
    262268995, 262290914, 262312795, 262334637, 262356440, 262378205, 262399931, 262421618,
    262443267, 262464878, 262486450, 262507983, 262529477, 262550933, 262572351, 262593729,
    262615070, 262636371, 262657634, 262678858, 262700044, 262721191, 262742299, 262763369,
    262784400, 262805392, 262826346, 262847261, 262868138, 262888975, 262909774, 262930535,
    262951257, 262971940, 262992584, 263013190, 263033757, 263054286, 263074775, 263095226,
    263115639, 263136012, 263156347, 263176643, 263196901, 263217120, 263237300, 263257441,
    263277544, 263297608, 263317633, 263337620, 263357567, 263377477, 263397347, 263417178,
    263436971, 263456725, 263476441, 263496117, 263515755, 263535354, 263554915, 263574436,
    263593919, 263613363, 263632768, 263652135, 263671463, 263690751, 263710002, 263729213,
    263748386, 263767519, 263786614, 263805671, 263824688, 263843667, 263862607, 263881508,
    263900370, 263919193, 263937978, 263956724, 263975431, 263994099, 264012728, 264031318,
    264049870, 264068383, 264086857, 264105292, 264123688, 264142046, 264160364, 264178644,
    264196885, 264215087, 264233250, 264251375, 264269460, 264287507, 264305514, 264323483,
    264341413, 264359304, 264377156, 264394970, 264412744, 264430480, 264448177, 264465834,
    264483453, 264501033, 264518574, 264536077, 264553540, 264570964, 264588350, 264605696,
    264623004, 264640273, 264657502, 264674693, 264691845, 264708958, 264726032, 264743068,
    264760064, 264777021, 264793939, 264810819, 264827659, 264844461, 264861223, 264877947,
    264894632, 264911277, 264927884, 264944452, 264960981, 264977471, 264993922, 265010333,
    265026706, 265043040, 265059335, 265075591, 265091808, 265107986, 265124125, 265140225,
    265156286, 265172309, 265188292, 265204236, 265220141, 265236007, 265251834, 265267622,
    265283371, 265299081, 265314752, 265330384, 265345977, 265361531, 265377046, 265392521,
    265407958, 265423356, 265438715, 265454035, 265469315, 265484557, 265499759, 265514923,
    265530048, 265545133, 265560179, 265575187, 265590155, 265605084, 265619974, 265634825,
    265649638, 265664410, 265679144, 265693839, 265708495, 265723112, 265737689, 265752228,
    265766727, 265781187, 265795609, 265809991, 265824334, 265838638, 265852903, 265867129,
    265881315, 265895463, 265909571, 265923641, 265937671, 265951662, 265965614, 265979527,
    265993401, 266007235, 266021031, 266034787, 266048505, 266062183, 266075822, 266089422,
    266102983, 266116504, 266129987, 266143430, 266156834, 266170200, 266183526, 266196812,
    266210060, 266223268, 266236438, 266249568, 266262659, 266275711, 266288724, 266301697,
    266314632, 266327527, 266340383, 266353200, 266365977, 266378716, 266391415, 266404075,
    266416696, 266429278, 266441821, 266454324, 266466789, 266479214, 266491600, 266503946,
    266516254, 266528522, 266540751, 266552941, 266565092, 266577203, 266589276, 266601309,
    266613302, 266625257, 266637173, 266649049, 266660886, 266672684, 266684442, 266696162,
    266707842, 266719483, 266731084, 266742647, 266754170, 266765654, 266777099, 266788504,
    266799871, 266811198, 266822486, 266833734, 266844944, 266856114, 266867244, 266878336,
    266889388, 266900402, 266911375, 266922310, 266933205, 266944061, 266954878, 266965656,
    266976394, 266987093, 266997753, 267008373, 267018955, 267029497, 267039999, 267050463,
    267060887, 267071272, 267081617, 267091924, 267102191, 267112418, 267122607, 267132756,
    267142866, 267152937, 267162968, 267172960, 267182913, 267192826, 267202700, 267212535,
    267222331, 267232087, 267241804, 267251481, 267261120, 267270719, 267280278, 267289799,
    267299280, 267308722, 267318124, 267327487, 267336811, 267346096, 267355341, 267364547,
    267373713, 267382841, 267391929, 267400977, 267409987, 267418956, 267427887, 267436778,
    267445630, 267454443, 267463216, 267471950, 267480645, 267489300, 267497916, 267506493,
    267515030, 267523528, 267531986, 267540406, 267548786, 267557126, 267565427, 267573689,
    267581912, 267590095, 267598238, 267606343, 267614408, 267622434, 267630420, 267638367,
    267646275, 267654143, 267661972, 267669761, 267677512, 267685222, 267692894, 267700526,
    267708119, 267715672, 267723186, 267730660, 267738096, 267745491, 267752848, 267760165,
    267767443, 267774681, 267781880, 267789039, 267796160, 267803240, 267810282, 267817284,
    267824246, 267831170, 267838053, 267844898, 267851703, 267858469, 267865195, 267871882,
    267878529, 267885137, 267891706, 267898235, 267904725, 267911176, 267917587, 267923958,
    267930291, 267936584, 267942837, 267949051, 267955226, 267961361, 267967457, 267973513,
    267979530, 267985508, 267991446, 267997345, 268003204, 268009024, 268014805, 268020546,
    268026248, 268031910, 268037533, 268043116, 268048660, 268054165, 268059630, 268065056,
    268070442, 268075789, 268081097, 268086365, 268091593, 268096783, 268101932, 268107043,
    268112114, 268117145, 268122137, 268127090, 268132003, 268136877, 268141711, 268146506,
    268151262, 268155978, 268160654, 268165291, 268169889, 268174447, 268178966, 268183445,
    268187885, 268192286, 268196647, 268200969, 268205251, 268209494, 268213697, 268217861,
    268221985, 268226070, 268230115, 268234122, 268238088, 268242015, 268245903, 268249751,
    268253560, 268257329, 268261059, 268264750, 268268401, 268272012, 268275584, 268279117,
    268282610, 268286064, 268289478, 268292853, 268296188, 268299484, 268302740, 268305957,
    268309135, 268312273, 268315372, 268318431, 268321450, 268324431, 268327371, 268330273,
    268333134, 268335957, 268338740, 268341483, 268344187, 268346852, 268349477, 268352062,
    268354608, 268357115, 268359582, 268362010, 268364398, 268366747, 268369056, 268371326,
    268373556, 268375747, 268377899, 268380010, 268382083, 268384116, 268386109, 268388064,
    268389978, 268391853, 268393689, 268395485, 268397242, 268398959, 268400637, 268402275,
    268403874, 268405433, 268406953, 268408433, 268409874, 268411276, 268412638, 268413960,
    268415243, 268416487, 268417691, 268418855, 268419981, 268421066, 268422112, 268423119,
    268424086, 268425014, 268425902, 268426751, 268427560, 268428330, 268429061, 268429751,
    268430403, 268431015, 268431587, 268432120, 268432614, 268433068, 268433482, 268433857,
    268434193, 268434489, 268434745, 268434963, 268435140, 268435278, 268435377, 268435436,
    268435456, 268435436, 268435377, 268435278, 268435140, 268434963, 268434745, 268434489,
    268434193, 268433857, 268433482, 268433068, 268432614, 268432120, 268431587, 268431015,
    268430403, 268429751, 268429061, 268428330, 268427560, 268426751, 268425902, 268425014,
    268424086, 268423119, 268422112, 268421066, 268419981, 268418855, 268417691, 268416487,
    268415243, 268413960, 268412638, 268411276, 268409874, 268408433, 268406953, 268405433,
    268403874, 268402275, 268400637, 268398959, 268397242, 268395485, 268393689, 268391853,
    268389978, 268388064, 268386109, 268384116, 268382083, 268380010, 268377899, 268375747,
    268373556, 268371326, 268369056, 268366747, 268364398, 268362010, 268359582, 268357115,
    268354608, 268352062, 268349477, 268346852, 268344187, 268341483, 268338740, 268335957,
    268333134, 268330273, 268327371, 268324431, 268321450, 268318431, 268315372, 268312273,
    268309135, 268305957, 268302740, 268299484, 268296188, 268292853, 268289478, 268286064,
    268282610, 268279117, 268275584, 268272012, 268268401, 268264750, 268261059, 268257329,
    268253560, 268249751, 268245903, 268242015, 268238088, 268234122, 268230115, 268226070,
    268221985, 268217861, 268213697, 268209494, 268205251, 268200969, 268196647, 268192286,
    268187885, 268183445, 268178966, 268174447, 268169889, 268165291, 268160654, 268155978,
    268151262, 268146506, 268141711, 268136877, 268132003, 268127090, 268122137, 268117145,
    268112114, 268107043, 268101932, 268096783, 268091593, 268086365, 268081097, 268075789,
    268070442, 268065056, 268059630, 268054165, 268048660, 268043116, 268037533, 268031910,
    268026248, 268020546, 268014805, 268009024, 268003204, 267997345, 267991446, 267985508,
    267979530, 267973513, 267967457, 267961361, 267955226, 267949051, 267942837, 267936584,
    267930291, 267923958, 267917587, 267911176, 267904725, 267898235, 267891706, 267885137,
    267878529, 267871882, 267865195, 267858469, 267851703, 267844898, 267838053, 267831170,
    267824246, 267817284, 267810282, 267803240, 267796160, 267789039, 267781880, 267774681,
    267767443, 267760165, 267752848, 267745491, 267738096, 267730660, 267723186, 267715672,
    267708119, 267700526, 267692894, 267685222, 267677512, 267669761, 267661972, 267654143,
    267646275, 267638367, 267630420, 267622434, 267614408, 267606343, 267598238, 267590095,
    267581912, 267573689, 267565427, 267557126, 267548786, 267540406, 267531986, 267523528,
    267515030, 267506493, 267497916, 267489300, 267480645, 267471950, 267463216, 267454443,
    267445630, 267436778, 267427887, 267418956, 267409987, 267400977, 267391929, 267382841,
    267373713, 267364547, 267355341, 267346096, 267336811, 267327487, 267318124, 267308722,
    267299280, 267289799, 267280278, 267270719, 267261120, 267251481, 267241804, 267232087,
    267222331, 267212535, 267202700, 267192826, 267182913, 267172960, 267162968, 267152937,
    267142866, 267132756, 267122607, 267112418, 267102191, 267091924, 267081617, 267071272,
    267060887, 267050463, 267039999, 267029497, 267018955, 267008373, 266997753, 266987093,
    266976394, 266965656, 266954878, 266944061, 266933205, 266922310, 266911375, 266900402,
    266889388, 266878336, 266867244, 266856114, 266844944, 266833734, 266822486, 266811198,
    266799871, 266788504, 266777099, 266765654, 266754170, 266742647, 266731084, 266719483,
    266707842, 266696162, 266684442, 266672684, 266660886, 266649049, 266637173, 266625257,
    266613302, 266601309, 266589276, 266577203, 266565092, 266552941, 266540751, 266528522,
    266516254, 266503946, 266491600, 266479214, 266466789, 266454324, 266441821, 266429278,
    266416696, 266404075, 266391415, 266378716, 266365977, 266353200, 266340383, 266327527,
    266314632, 266301697, 266288724, 266275711, 266262659, 266249568, 266236438, 266223268,
    266210060, 266196812, 266183526, 266170200, 266156834, 266143430, 266129987, 266116504,
    266102983, 266089422, 266075822, 266062183, 266048505, 266034787, 266021031, 266007235,
    265993401, 265979527, 265965614, 265951662, 265937671, 265923641, 265909571, 265895463,
    265881315, 265867129, 265852903, 265838638, 265824334, 265809991, 265795609, 265781187,
    265766727, 265752228, 265737689, 265723112, 265708495, 265693839, 265679144, 265664410,
    265649638, 265634825, 265619974, 265605084, 265590155, 265575187, 265560179, 265545133,
    265530048, 265514923, 265499759, 265484557, 265469315, 265454035, 265438715, 265423356,
    265407958, 265392521, 265377046, 265361531, 265345977, 265330384, 265314752, 265299081,
    265283371, 265267622, 265251834, 265236007, 265220141, 265204236, 265188292, 265172309,
    265156286, 265140225, 265124125, 265107986, 265091808, 265075591, 265059335, 265043040,
    265026706, 265010333, 264993922, 264977471, 264960981, 264944452, 264927884, 264911277,
    264894632, 264877947, 264861223, 264844461, 264827659, 264810819, 264793939, 264777021,
    264760064, 264743068, 264726032, 264708958, 264691845, 264674693, 264657502, 264640273,
    264623004, 264605696, 264588350, 264570964, 264553540, 264536077, 264518574, 264501033,
    264483453, 264465834, 264448177, 264430480, 264412744, 264394970, 264377156, 264359304,
    264341413, 264323483, 264305514, 264287507, 264269460, 264251375, 264233250, 264215087,
    264196885, 264178644, 264160364, 264142046, 264123688, 264105292, 264086857, 264068383,
    264049870, 264031318, 264012728, 263994099, 263975431, 263956724, 263937978, 263919193,
    263900370, 263881508, 263862607, 263843667, 263824688, 263805671, 263786614, 263767519,
    263748386, 263729213, 263710002, 263690751, 263671463, 263652135, 263632768, 263613363,
    263593919, 263574436, 263554915, 263535354, 263515755, 263496117, 263476441, 263456725,
    263436971, 263417178, 263397347, 263377477, 263357567, 263337620, 263317633, 263297608,
    263277544, 263257441, 263237300, 263217120, 263196901, 263176643, 263156347, 263136012,
    263115639, 263095226, 263074775, 263054286, 263033757, 263013190, 262992584, 262971940,
    262951257, 262930535, 262909774, 262888975, 262868138, 262847261, 262826346, 262805392,
    262784400, 262763369, 262742299, 262721191, 262700044, 262678858, 262657634, 262636371,
    262615070, 262593729, 262572351, 262550933, 262529477, 262507983, 262486450, 262464878,
    262443267, 262421618, 262399931, 262378205, 262356440, 262334637, 262312795, 262290914,
    262268995, 262247037, 262225041, 262203006, 262180933, 262158821, 262136671, 262114482,
    262092254, 262069988, 262047683, 262025340, 262002958, 261980538, 261958079, 261935582,
    261913046, 261890472, 261867859, 261845208, 261822518, 261799789, 261777022, 261754217,
    261731373, 261708491, 261685570, 261662610, 261639613, 261616576, 261593502, 261570388,
    261547237, 261524046, 261500818, 261477551, 261454245, 261430901, 261407518, 261384098,
    261360638, 261337140, 261313604, 261290029, 261266416, 261242765, 261219075, 261195347,
    261171580, 261147775, 261123931, 261100049, 261076129, 261052170, 261028173, 261004137,
    260980063, 260955951, 260931800, 260907611, 260883383, 260859118, 260834813, 260810471,
    260786090, 260761671, 260737213, 260712717, 260688183, 260663610, 260638999, 260614350,
    260589662, 260564936, 260540172, 260515369, 260490529, 260465649, 260440732, 260415776,
    260390782, 260365749, 260340679, 260315570, 260290422, 260265237, 260240013, 260214751,
    260189450, 260164112, 260138735, 260113320, 260087866, 260062375, 260036845, 260011276,
    259985670, 259960025, 259934342, 259908621, 259882862, 259857065, 259831229, 259805355,
    259779443, 259753492, 259727504, 259701477, 259675412, 259649309, 259623167, 259596988,
    259570770, 259544514, 259518220, 259491888, 259465517, 259439109, 259412662, 259386177,
    259359654, 259333093, 259306494, 259279856, 259253181, 259226467, 259199715, 259172925,
    259146097, 259119231, 259092327, 259065384, 259038404, 259011385, 258984329, 258957234,
    258930101, 258902930, 258875721, 258848474, 258821189, 258793866, 258766504, 258739105,
    258711668, 258684192, 258656679, 258629127, 258601538, 258573910, 258546245, 258518541,
    258490799, 258463020, 258435202, 258407346, 258379453, 258351521, 258323551, 258295544,
    258267498, 258239414, 258211293, 258183133, 258154935, 258126700, 258098426, 258070115,
    258041766, 258013378, 257984953, 257956490, 257927988, 257899449, 257870872, 257842257,
    257813604, 257784914, 257756185, 257727418, 257698614, 257669771, 257640891, 257611973,
    257583017, 257554023, 257524991, 257495921, 257466813, 257437668, 257408485, 257379263,
    257350004, 257320708, 257291373, 257262000, 257232590, 257203142, 257173656, 257144132,
    257114570, 257084970, 257055333, 257025658, 256995945, 256966194, 256936406, 256906579,
    256876715, 256846814, 256816874, 256786896, 256756881, 256726828, 256696738, 256666609,
    256636443, 256606239, 256575997, 256545718, 256515401, 256485046, 256454653, 256424223,
    256393755, 256363249, 256332706, 256302125, 256271506, 256240849, 256210155, 256179423,
    256148654, 256117847, 256087002, 256056119, 256025199, 255994241, 255963246, 255932212,
    255901142, 255870033, 255838887, 255807703, 255776482, 255745223, 255713927, 255682593,
    255651221, 255619811, 255588365, 255556880, 255525358, 255493798, 255462201, 255430566,
    255398894, 255367184, 255335436, 255303651, 255271829, 255239968, 255208071, 255176135,
    255144163, 255112152, 255080105, 255048019, 255015896, 254983736, 254951538, 254919303,
    254887030, 254854720, 254822372, 254789987, 254757564, 254725104, 254692606, 254660071,
    254627499, 254594888, 254562241, 254529556, 254496834, 254464074, 254431277, 254398442,
    254365570, 254332661, 254299714, 254266730, 254233708, 254200649, 254167553, 254134419,
    254101248, 254068039, 254034793, 254001510, 253968189, 253934832, 253901436, 253868004,
    253834534, 253801026, 253767482, 253733900, 253700280, 253666624, 253632930, 253599199,
    253565430, 253531624, 253497781, 253463901, 253429983, 253396028, 253362036, 253328007,
    253293940, 253259836, 253225695, 253191517, 253157301, 253123048, 253088758, 253054431,
    253020066, 252985664, 252951225, 252916749, 252882236, 252847685, 252813098, 252778473,
    252743810, 252709111, 252674375, 252639601, 252604790, 252569943, 252535057, 252500135,
    252465176, 252430179, 252395146, 252360075, 252324967, 252289822, 252254640, 252219421,
    252184165, 252148872, 252113541, 252078174, 252042769, 252007328, 251971849, 251936333,
    251900781, 251865191, 251829564, 251793900, 251758199, 251722461, 251686686, 251650874,
    251615025, 251579139, 251543216, 251507256, 251471259, 251435225, 251399154, 251363046,
    251326901, 251290719, 251254501, 251218245, 251181952, 251145622, 251109256, 251072852,
    251036412, 250999935, 250963420, 250926869, 250890281, 250853656, 250816994, 250780295,
    250743560, 250706787, 250669978, 250633132, 250596248, 250559328, 250522372, 250485378,
    250448347, 250411280, 250374176, 250337035, 250299857, 250262642, 250225391, 250188103,
    250150778, 250113416, 250076017, 250038582, 250001110, 249963601, 249926055, 249888473,
    249850854, 249813198, 249775505, 249737776, 249700009, 249662207, 249624367, 249586491,
    249548578, 249510628, 249472642, 249434619, 249396559, 249358462, 249320329, 249282160,
    249243953, 249205710, 249167430, 249129114, 249090761, 249052371, 249013945, 248975482,
    248936982, 248898446, 248859874, 248821264, 248782618, 248743936, 248705217, 248666461,
    248627669, 248588840, 248549974, 248511073, 248472134, 248433159, 248394147, 248355099,
    248316015, 248276894, 248237736, 248198542, 248159311, 248120044, 248080740, 248041400,
    248002024, 247962611, 247923161, 247883675, 247844152, 247804594, 247764998, 247725366,
    247685698, 247645993, 247606252, 247566475, 247526661, 247486811, 247446924, 247407001,
    247367041, 247327045, 247287013, 247246945, 247206840, 247166698, 247126521, 247086307,
    247046056, 247005770, 246965447, 246925087, 246884692, 246844260, 246803791, 246763287,
    246722746, 246682169, 246641555, 246600906, 246560220, 246519497, 246478739, 246437944,
    246397113, 246356246, 246315343, 246274403, 246233427, 246192415, 246151367, 246110282,
    246069161, 246028005, 245986811, 245945582, 245904317, 245863015, 245821677, 245780304,
    245738894, 245697447, 245655965, 245614447, 245572892, 245531301, 245489675, 245448012,
    245406313, 245364578, 245322806, 245280999, 245239156, 245197276, 245155361, 245113409,
    245071422, 245029398, 244987339, 244945243, 244903111, 244860944, 244818740, 244776500,
    244734224, 244691913, 244649565, 244607181, 244564762, 244522306, 244479814, 244437287,
    244394723, 244352124, 244309489, 244266817, 244224110, 244181367, 244138588, 244095773,
    244052922, 244010035, 243967113, 243924154, 243881160, 243838130, 243795063, 243751961,
    243708824, 243665650, 243622441, 243579195, 243535914, 243492597, 243449244, 243405856,
    243362431, 243318971, 243275475, 243231944, 243188376, 243144773, 243101134, 243057459,
    243013748, 242970002, 242926220, 242882402, 242838549, 242794660, 242750735, 242706774,
    242662778, 242618746, 242574679, 242530575, 242486436, 242442262, 242398051, 242353805,
    242309524, 242265207, 242220854, 242176465, 242132041, 242087581, 242043086, 241998555,
    241953989, 241909387, 241864749, 241820076, 241775367, 241730623, 241685843, 241641027,
    241596176, 241551290, 241506368, 241461410, 241416417, 241371389, 241326325, 241281225,
    241236090, 241190919, 241145713, 241100472, 241055195, 241009883, 240964535, 240919152,
    240873733, 240828279, 240782789, 240737264, 240691704, 240646108, 240600477, 240554811,
    240509109, 240463372, 240417599, 240371791, 240325948, 240280069, 240234155, 240188206,
    240142221, 240096201, 240050146, 240004055, 239957929, 239911768, 239865571, 239819340,
    239773073, 239726770, 239680433, 239634060, 239587652, 239541209, 239494730, 239448216,
    239401668, 239355083, 239308464, 239261809, 239215120, 239168395, 239121635, 239074839,
    239028009, 238981144, 238934243, 238887307, 238840336, 238793330, 238746289, 238699212,
    238652101, 238604954, 238557773, 238510556, 238463304, 238416017, 238368695, 238321338,
    238273946, 238226519, 238179057, 238131560, 238084028, 238036461, 237988858, 237941221,
    237893549, 237845842, 237798100, 237750323, 237702510, 237654663, 237606781, 237558864,
    237510913, 237462926, 237414904, 237366847, 237318756, 237270629, 237222468, 237174272,
    237126041, 237077775, 237029474, 236981138, 236932767, 236884362, 236835922, 236787447,
    236738937, 236690392, 236641812, 236593198, 236544549, 236495865, 236447146, 236398393,
    236349605, 236300782, 236251924, 236203031, 236154104, 236105142, 236056145, 236007114,
    235958048, 235908947, 235859811, 235810641, 235761436, 235712197, 235662923, 235613614,
    235564270, 235514892, 235465479, 235416032, 235366550, 235317033, 235267482, 235217896,
    235168275, 235118620, 235068930, 235019206, 234969447, 234919654, 234869826, 234819964,
    234770067, 234720135, 234670169, 234620169, 234570134, 234520064, 234469960, 234419822,
    234369649, 234319441, 234269199, 234218923, 234168612, 234118267, 234067887, 234017473,
    233967025, 233916542, 233866024, 233815473, 233764886, 233714266, 233663611, 233612922,
    233562198, 233511440, 233460648, 233409821, 233358960, 233308065, 233257136, 233206172,
    233155174, 233104141, 233053074, 233001973, 232950838, 232899668, 232848465, 232797227,
    232745954, 232694648, 232643307, 232591932, 232540523, 232489080, 232437602, 232386090,
    232334544, 232282964, 232231350, 232179702, 232128019, 232076302, 232024552, 231972767,
    231920948, 231869094, 231817207, 231765286, 231713330, 231661341, 231609317, 231557260,
    231505168, 231453042, 231400882, 231348689, 231296461, 231244199, 231191903, 231139573,
    231087209, 231034811, 230982380, 230929914, 230877414, 230824880, 230772313, 230719711,
    230667075, 230614406, 230561703, 230508965, 230456194, 230403389, 230350550, 230297677,
    230244771, 230191830, 230138856, 230085847, 230032805, 229979729, 229926619, 229873476,
    229820298, 229767087, 229713842, 229660564, 229607251, 229553905, 229500525, 229447111,
    229393663, 229340182, 229286667, 229233118, 229179536, 229125920, 229072270, 229018586,
    228964869, 228911118, 228857333, 228803515, 228749663, 228695778, 228641859, 228587906,
    228533919, 228479899, 228425846, 228371759, 228317638, 228263483, 228209296, 228155074,
    228100819, 228046530, 227992208, 227937853, 227883463, 227829041, 227774584, 227720095,
    227665572, 227611015, 227556425, 227501801, 227447144, 227392453, 227337729, 227282972,
    227228181, 227173357, 227118499, 227063608, 227008684, 226953726, 226898735, 226843710,
    226788652, 226733561, 226678436, 226623278, 226568087, 226512862, 226457604, 226402313,
    226346988, 226291630, 226236239, 226180815, 226125357, 226069866, 226014342, 225958785,
    225903194, 225847570, 225791913, 225736223, 225680499, 225624743, 225568953, 225513130,
    225457274, 225401384, 225345462, 225289506, 225233517, 225177495, 225121440, 225065352,
    225009231, 224953077, 224896889, 224840669, 224784415, 224728129, 224671809, 224615456,
    224559071, 224502652, 224446200, 224389715, 224333198, 224276647, 224220063, 224163446,
    224106797, 224050114, 223993398, 223936650, 223879868, 223823054, 223766206, 223709326,
    223652413, 223595467, 223538488, 223481476, 223424432, 223367354, 223310244, 223253101,
    223195925, 223138716, 223081474, 223024199, 222966892, 222909552, 222852179, 222794774,
    222737335, 222679864, 222622360, 222564823, 222507254, 222449652, 222392017, 222334350,
    222276649, 222218916, 222161151, 222103353, 222045522, 221987658, 221929762, 221871833,
    221813871, 221755877, 221697850, 221639791, 221581699, 221523575, 221465417, 221407228,
    221349006, 221290751, 221232463, 221174143, 221115791, 221057406, 220998989, 220940539,
    220882056, 220823541, 220764994, 220706414, 220647802, 220589157, 220530480, 220471770,
    220413028, 220354254, 220295447, 220236607, 220177736, 220118832, 220059895, 220000926,
    219941925, 219882892, 219823826, 219764728, 219705597, 219646434, 219587239, 219528012,
    219468752, 219409460, 219350136, 219290779, 219231391, 219171970, 219112516, 219053031,
    218993513, 218933964, 218874381, 218814767, 218755121, 218695442, 218635731, 218575988,
    218516213, 218456406, 218396567, 218336695, 218276792, 218216856, 218156888, 218096889,
    218036857, 217976793, 217916697, 217856568, 217796408, 217736216, 217675992, 217615736,
    217555448, 217495127, 217434775, 217374391, 217313975, 217253527, 217193047, 217132535,
    217071991, 217011415, 216950807, 216890168, 216829496, 216768793, 216708057, 216647290,
    216586491, 216525660, 216464797, 216403903, 216342976, 216282018, 216221028, 216160006,
    216098952, 216037867, 215976750, 215915601, 215854420, 215793208, 215731964, 215670688,
    215609380, 215548041, 215486670, 215425267, 215363832, 215302366, 215240869, 215179339,
    215117778, 215056185, 214994561, 214932905, 214871218, 214809498, 214747748, 214685965,
    214624151, 214562306, 214500429, 214438520, 214376580, 214314609, 214252605, 214190571,
    214128505, 214066407, 214004278, 213942117, 213879925, 213817702, 213755447, 213693160,
    213630842, 213568493, 213506112, 213443700, 213381257, 213318782, 213256276, 213193738,
    213131169, 213068569, 213005937, 212943275, 212880580, 212817855, 212755098, 212692310,
    212629490, 212566640, 212503758, 212440844, 212377900, 212314924, 212251917, 212188879,
    212125810, 212062709, 211999578, 211936415, 211873221, 211809995, 211746739, 211683451,
    211620133, 211556783, 211493402, 211429990, 211366547, 211303073, 211239568, 211176031,
    211112464, 211048865, 210985236, 210921575, 210857884, 210794161, 210730408, 210666623,
    210602808, 210538961, 210475084, 210411176, 210347236, 210283266, 210219265, 210155233,
    210091170, 210027076, 209962951, 209898795, 209834609, 209770391, 209706143, 209641864,
    209577554, 209513213, 209448842, 209384439, 209320006, 209255542, 209191047, 209126522,
    209061966, 208997379, 208932761, 208868112, 208803433, 208738723, 208673983, 208609212,
    208544410, 208479577, 208414714, 208349820, 208284895, 208219940, 208154954, 208089938,
    208024891, 207959813, 207894705, 207829566, 207764396, 207699197, 207633966, 207568705,
    207503414, 207438091, 207372739, 207307356, 207241942, 207176498, 207111024, 207045519,
    206979983, 206914418, 206848821, 206783195, 206717538, 206651850, 206586132, 206520384,
    206454605, 206388796, 206322957, 206257087, 206191187, 206125257, 206059296, 205993305,
    205927284, 205861232, 205795150, 205729038, 205662896, 205596723, 205530520, 205464287,
    205398024, 205331730, 205265407, 205199053, 205132669, 205066254, 204999810, 204933335,
    204866831, 204800296, 204733731, 204667136, 204600511, 204533856, 204467170, 204400455,
    204333709, 204266934, 204200128, 204133293, 204066427, 203999532, 203932606, 203865650,
    203798665, 203731649, 203664604, 203597528, 203530423, 203463288, 203396122, 203328927,
    203261702, 203194447, 203127162, 203059847, 202992503, 202925128, 202857724, 202790290,
    202722826, 202655332, 202587809, 202520255, 202452672, 202385059, 202317416, 202249744,
    202182042, 202114310, 202046548, 201978757, 201910936, 201843085, 201775205, 201707295,
    201639355, 201571385, 201503386, 201435357, 201367299, 201299211, 201231094, 201162946,
    201094770, 201026563, 200958327, 200890062, 200821767, 200753443, 200685088, 200616705,
    200548292, 200479849, 200411377, 200342876, 200274345, 200205784, 200137194, 200068575,
    199999926, 199931248, 199862541, 199793804, 199725037, 199656242, 199587417, 199518562,
    199449678, 199380765, 199311823, 199242851, 199173850, 199104820, 199035760, 198966671,
    198897553, 198828406, 198759229, 198690023, 198620788, 198551524, 198482230, 198412908,
    198343556, 198274175, 198204765, 198135325, 198065857, 197996359, 197926832, 197857277,
    197787692, 197718078, 197648435, 197578762, 197509061, 197439331, 197369571, 197299783,
    197229966, 197160119, 197090244, 197020340, 196950406, 196880444, 196810453, 196740433,
    196670384, 196600305, 196530198, 196460063, 196389898, 196319704, 196249482, 196179230,
    196108950, 196038641, 195968303, 195897936, 195827541, 195757117, 195686663, 195616182,
    195545671, 195475131, 195404563, 195333966, 195263341, 195192686, 195122003, 195051291,
    194980551, 194909782, 194838984, 194768158, 194697303, 194626419, 194555506, 194484566,
    194413596, 194342598, 194271571, 194200516, 194129432, 194058319, 193987179, 193916009,
    193844811, 193773585, 193702329, 193631046, 193559734, 193488394, 193417025, 193345627,
    193274202, 193202747, 193131265, 193059754, 192988214, 192916646, 192845050, 192773426,
    192701773, 192630092, 192558382, 192486644, 192414878, 192343084, 192271261, 192199410,
    192127530, 192055623, 191983687, 191911723, 191839731, 191767710, 191695662, 191623585,
    191551480, 191479346, 191407185, 191334995, 191262778, 191190532, 191118258, 191045956,
    190973626, 190901268, 190828881, 190756467, 190684025, 190611554, 190539056, 190466529,
    190393975, 190321392, 190248782, 190176143, 190103477, 190030782, 189958060, 189885309,
    189812531, 189739725, 189666891, 189594029, 189521139, 189448222, 189375276, 189302303,
    189229301, 189156272, 189083215, 189010131, 188937018, 188863878, 188790710, 188717514,
    188644290, 188571039, 188497760, 188424453, 188351119, 188277756, 188204366, 188130949,
    188057504, 187984031, 187910530, 187837002, 187763446, 187689863, 187616252, 187542613,
    187468947, 187395253, 187321532, 187247783, 187174007, 187100203, 187026371, 186952512,
    186878626, 186804712, 186730770, 186656802, 186582805, 186508781, 186434730, 186360652,
    186286546, 186212412, 186138251, 186064063, 185989848, 185915605, 185841334, 185767037,
    185692712, 185618360, 185543980, 185469573, 185395139, 185320678, 185246189, 185171674,
    185097131, 185022560, 184947963, 184873338, 184798686, 184724007, 184649301, 184574567,
    184499807, 184425019, 184350204, 184275363, 184200494, 184125597, 184050674, 183975724,
    183900747, 183825742, 183750711, 183675653, 183600567, 183525455, 183450315, 183375149,
    183299956, 183224735, 183149488, 183074214, 182998913, 182923585, 182848230, 182772848,
    182697439, 182622004, 182546541, 182471052, 182395536, 182319993, 182244423, 182168827,
    182093203, 182017553, 181941876, 181866172, 181790442, 181714685, 181638901, 181563090,
    181487253, 181411389, 181335499, 181259581, 181183637, 181107667, 181031669, 180955645,
    180879595, 180803518, 180727414, 180651284, 180575127, 180498944, 180422734, 180346497,
    180270234, 180193945, 180117629, 180041286, 179964917, 179888522, 179812100, 179735652,
    179659177, 179582676, 179506148, 179429594, 179353014, 179276407, 179199774, 179123114,
    179046428, 178969716, 178892978, 178816213, 178739422, 178662604, 178585761, 178508891,
    178431995, 178355072, 178278123, 178201149, 178124148, 178047120, 177970067, 177892987,
    177815881, 177738749, 177661591, 177584407, 177507197, 177429960, 177352698, 177275409,
    177198094, 177120754, 177043387, 176965994, 176888575, 176811130, 176733659, 176656163,
    176578640, 176501091, 176423516, 176345915, 176268289, 176190636, 176112958, 176035253,
    175957523, 175879767, 175801985, 175724177, 175646343, 175568484, 175490598, 175412687,
    175334750, 175256787, 175178799, 175100784, 175022744, 174944678, 174866587, 174788470,
    174710327, 174632158, 174553964, 174475744, 174397498, 174319227, 174240930, 174162607,
    174084259, 174005885, 173927486, 173849061, 173770610, 173692134, 173613633, 173535105,
    173456553, 173377975, 173299371, 173220742, 173142087, 173063407, 172984701, 172905970,
    172827214, 172748432, 172669625, 172590792, 172511934, 172433051, 172354142, 172275208,
    172196248, 172117263, 172038253, 171959218, 171880157, 171801071, 171721960, 171642824,
    171563662, 171484475, 171405263, 171326025, 171246763, 171167475, 171088162, 171008824,
    170929461, 170850072, 170770659, 170691220, 170611756, 170532267, 170452754, 170373215,
    170293651, 170214061, 170134447, 170054808, 169975144, 169895455, 169815741, 169736002,
    169656238, 169576449, 169496635, 169416796, 169336932, 169257043, 169177130, 169097191,
    169017228, 168937240, 168857227, 168777189, 168697126, 168617038, 168536926, 168456789,
    168376627, 168296440, 168216229, 168135993, 168055732, 167975447, 167895136, 167814801,
    167734442, 167654057, 167573648, 167493215, 167412756, 167332274, 167251766, 167171234,
    167090677, 167010096, 166929490, 166848860, 166768205, 166687526, 166606822, 166526093,
    166445340, 166364563, 166283761, 166202935, 166122084, 166041209, 165960309, 165879385,
    165798437, 165717464, 165636467, 165555445, 165474399, 165393329, 165312235, 165231116,
    165149973, 165068805, 164987613, 164906397, 164825157, 164743893, 164662604, 164581291,
    164499954, 164418593, 164337207, 164255797, 164174364, 164092906, 164011424, 163929917,
    163848387, 163766833, 163685254, 163603651, 163522025, 163440374, 163358699, 163277001,
    163195278, 163113531, 163031760, 162949965, 162868147, 162786304, 162704437, 162622547,
    162540633, 162458694, 162376732, 162294746, 162212736, 162130702, 162048644, 161966563,
    161884457, 161802328, 161720175, 161637999, 161555798, 161473574, 161391326, 161309054,
    161226759, 161144439, 161062096, 160979730, 160897340, 160814926, 160732488, 160650027,
    160567542, 160485034, 160402502, 160319946, 160237367, 160154764, 160072138, 159989488,
    159906814, 159824118, 159741397, 159658653, 159575886, 159493095, 159410281, 159327443,
    159244582, 159161697, 159078789, 158995858, 158912903, 158829925, 158746923, 158663898,
    158580850, 158497778, 158414684, 158331565, 158248424, 158165259, 158082071, 157998860,
    157915626, 157832368, 157749087, 157665783, 157582456, 157499105, 157415732, 157332335,
    157248915, 157165472, 157082006, 156998517, 156915004, 156831469, 156747910, 156664329,
    156580724, 156497097, 156413446, 156329772, 156246076, 156162356, 156078614, 155994848,
    155911060, 155827248, 155743414, 155659557, 155575677, 155491774, 155407848, 155323899,
    155239928, 155155933, 155071916, 154987876, 154903813, 154819728, 154735619, 154651488,
    154567334, 154483158, 154398959, 154314737, 154230492, 154146224, 154061934, 153977622,
    153893286, 153808928, 153724548, 153640145, 153555719, 153471270, 153386799, 153302306,
    153217790, 153133251, 153048690, 152964106, 152879500, 152794872, 152710221, 152625547,
    152540851, 152456133, 152371392, 152286629, 152201843, 152117035, 152032204, 151947352,
    151862477, 151777579, 151692659, 151607717, 151522753, 151437766, 151352757, 151267726,
    151182673, 151097597, 151012499, 150927379, 150842237, 150757072, 150671886, 150586677,
    150501446, 150416193, 150330918, 150245620, 150160301, 150074959, 149989596, 149904210,
    149818802, 149733373, 149647921, 149562447, 149476952, 149391434, 149305894, 149220332,
    149134749, 149049143, 148963516, 148877867, 148792195, 148706502, 148620787, 148535050,
    148449292, 148363511, 148277709, 148191884, 148106039, 148020171, 147934281, 147848370,
    147762437, 147676482, 147590506, 147504508, 147418488, 147332446, 147246383, 147160298,
    147074192, 146988063, 146901914, 146815742, 146729549, 146643335, 146557099, 146470841,
    146384562, 146298261, 146211939, 146125595, 146039230, 145952843, 145866435, 145780005,
    145693554, 145607082, 145520588, 145434073, 145347536, 145260978, 145174399, 145087798,
    145001176, 144914532, 144827867, 144741181, 144654474, 144567745, 144480995, 144394224,
    144307432, 144220618, 144133784, 144046928, 143960050, 143873152, 143786233, 143699292,
    143612330, 143525347, 143438343, 143351318, 143264272, 143177205, 143090116, 143003007,
    142915876, 142828725, 142741553, 142654359, 142567145, 142479909, 142392653, 142305376,
    142218078, 142130758, 142043418, 141956058, 141868676, 141781273, 141693850, 141606405,
    141518940, 141431454, 141343947, 141256420, 141168872, 141081302, 140993713, 140906102,
    140818471, 140730819, 140643146, 140555453, 140467738, 140380004, 140292248, 140204472,
    140116676, 140028859, 139941021, 139853162, 139765283, 139677384, 139589464, 139501523,
    139413562, 139325580, 139237578, 139149556, 139061513, 138973449, 138885365, 138797261,
    138709136, 138620991, 138532825, 138444639, 138356433, 138268206, 138179959, 138091692,
    138003405, 137915097, 137826768, 137738420, 137650051, 137561662, 137473253, 137384824,
    137296374, 137207904, 137119414, 137030904, 136942374, 136853823, 136765253, 136676662,
    136588051, 136499420, 136410770, 136322098, 136233407, 136144696, 136055965, 135967214,
    135878443, 135789652, 135700841, 135612010, 135523159, 135434288, 135345397, 135256486,
    135167556, 135078605, 134989635, 134900645, 134811634, 134722605, 134633555, 134544485,
    134455396, 134366287, 134277158, 134188010, 134098841, 134009653, 133920446, 133831218,
    133741971, 133652704, 133563418, 133474112, 133384786, 133295441, 133206076, 133116691,
    133027287, 132937863, 132848420, 132758957, 132669475, 132579973, 132490452, 132400911,
    132311351, 132221771, 132132172, 132042554, 131952916, 131863258, 131773581, 131683885,
    131594170, 131504435, 131414680, 131324907, 131235114, 131145302, 131055470, 130965620,
    130875750, 130785860, 130695952, 130606024, 130516077, 130426111, 130336126, 130246121,
    130156098, 130066055, 129975993, 129885912, 129795812, 129705693, 129615554, 129525397,
    129435221, 129345025, 129254811, 129164577, 129074325, 128984054, 128893763, 128803454,
    128713125, 128622778, 128532412, 128442027, 128351623, 128261200, 128170759, 128080298,
    127989819, 127899321, 127808804, 127718268, 127627713, 127537140, 127446548, 127355937,
    127265307, 127174659, 127083992, 126993306, 126902602, 126811879, 126721137, 126630377,
    126539598, 126448800, 126357984, 126267150, 126176296, 126085424, 125994534, 125903625,
    125812698, 125721752, 125630787, 125539804, 125448803, 125357783, 125266745, 125175688,
    125084613, 124993520, 124902408, 124811278, 124720129, 124628962, 124537777, 124446573,
    124355351, 124264111, 124172853, 124081576, 123990281, 123898968, 123807636, 123716287,
    123624919, 123533533, 123442129, 123350706, 123259266, 123167807, 123076331, 122984836,
    122893323, 122801792, 122710243, 122618676, 122527091, 122435488, 122343866, 122252227,
    122160570, 122068895, 121977202, 121885491, 121793762, 121702015, 121610251, 121518468,
    121426668, 121334849, 121243013, 121151159, 121059287, 120967398, 120875490, 120783565,
    120691622, 120599662, 120507683, 120415687, 120323673, 120231642, 120139592, 120047525,
    119955441, 119863339, 119771219, 119679081, 119586926, 119494754, 119402563, 119310356,
    119218130, 119125888, 119033627, 118941349, 118849054, 118756741, 118664411, 118572063,
    118479698, 118387315, 118294915, 118202498, 118110063, 118017611, 117925141, 117832654,
    117740150, 117647628, 117555090, 117462533, 117369960, 117277369, 117184762, 117092136,
    116999494, 116906834, 116814158, 116721464, 116628753, 116536024, 116443279, 116350516,
    116257737, 116164940, 116072126, 115979295, 115886447, 115793582, 115700700, 115607801,
    115514885, 115421952, 115329002, 115236035, 115143051, 115050050, 114957033, 114863998,
    114770946, 114677878, 114584793, 114491691, 114398572, 114305436, 114212283, 114119114,
    114025927, 113932724, 113839505, 113746268, 113653015, 113559745, 113466458, 113373155,
    113279835, 113186498, 113093145, 112999775, 112906389, 112812986, 112719566, 112626129,
    112532677, 112439207, 112345721, 112252219, 112158700, 112065164, 111971612, 111878044,
    111784459, 111690858, 111597240, 111503606, 111409955, 111316288, 111222605, 111128905,
    111035189, 110941457, 110847708, 110753943, 110660162, 110566364, 110472550, 110378720,
    110284874, 110191011, 110097133, 110003238, 109909327, 109815400, 109721456, 109627497,
    109533521, 109439529, 109345521, 109251497, 109157457, 109063401, 108969329, 108875241,
    108781137, 108687017, 108592881, 108498729, 108404561, 108310377, 108216177, 108121961,
    108027729, 107933481, 107839218, 107744939, 107650643, 107556332, 107462005, 107367663,
    107273304, 107178930, 107084540, 106990134, 106895713, 106801276, 106706823, 106612354,
    106517870, 106423370, 106328854, 106234323, 106139776, 106045214, 105950636, 105856042,
    105761433, 105666808, 105572168, 105477512, 105382841, 105288154, 105193452, 105098734,
    105004000, 104909252, 104814488, 104719708, 104624913, 104530103, 104435277, 104340436,
    104245580, 104150708, 104055821, 103960919, 103866001, 103771068, 103676120, 103581156,
    103486178, 103391184, 103296175, 103201150, 103106111, 103011056, 102915987, 102820902,
    102725802, 102630687, 102535556, 102440411, 102345251, 102250075, 102154885, 102059679,
    101964459, 101869223, 101773973, 101678707, 101583427, 101488132, 101392821, 101297496,
    101202156, 101106801, 101011431, 100916047, 100820647, 100725233, 100629804, 100534360,
    100438901, 100343427, 100247939, 100152436, 100056918, 99961386, 99865839, 99770277,
    99674700, 99579109, 99483503, 99387883, 99292248, 99196598, 99100934, 99005255,
    98909562, 98813854, 98718131, 98622394, 98526643, 98430877, 98335096, 98239301,
    98143492, 98047668, 97951830, 97855977, 97760110, 97664229, 97568333, 97472423,
    97376498, 97280560, 97184606, 97088639, 96992657, 96896661, 96800651, 96704627,
    96608588, 96512535, 96416468, 96320387, 96224292, 96128182, 96032059, 95935921,
    95839769, 95743603, 95647423, 95551229, 95455020, 95358798, 95262562, 95166312,
    95070047, 94973769, 94877477, 94781171, 94684851, 94588517, 94492169, 94395807,
    94299431, 94203042, 94106638, 94010221, 93913790, 93817345, 93720886, 93624414,
    93527927, 93431427, 93334914, 93238386, 93141845, 93045290, 92948721, 92852139,
    92755543, 92658934, 92562310, 92465674, 92369023, 92272359, 92175682, 92078991,
    91982286, 91885568, 91788836, 91692091, 91595332, 91498560, 91401774, 91304975,
    91208163, 91111337, 91014498, 90917645, 90820779, 90723900, 90627007, 90530101,
    90433181, 90336249, 90239303, 90142344, 90045371, 89948385, 89851386, 89754374,
    89657349, 89560310, 89463258, 89366194, 89269115, 89172024, 89074920, 88977803,
    88880672, 88783529, 88686372, 88589202, 88492020, 88394824, 88297615, 88200394,
    88103159, 88005911, 87908651, 87811377, 87714091, 87616792, 87519480, 87422155,
    87324817, 87227466, 87130102, 87032726, 86935337, 86837935, 86740520, 86643093,
    86545652, 86448199, 86350734, 86253255, 86155764, 86058260, 85960744, 85863215,
    85765673, 85668119, 85570552, 85472973, 85375381, 85277776, 85180159, 85082529,
    84984887, 84887232, 84789565, 84691886, 84594194, 84496489, 84398772, 84301043,
    84203301, 84105547, 84007780, 83910002, 83812210, 83714407, 83616591, 83518763,
    83420922, 83323070, 83225205, 83127328, 83029438, 82931536, 82833623, 82735697,
    82637759, 82539808, 82441846, 82343871, 82245884, 82147886, 82049875, 81951852,
    81853817, 81755770, 81657711, 81559640, 81461557, 81363462, 81265355, 81167236,
    81069105, 80970962, 80872807, 80774641, 80676462, 80578272, 80480069, 80381855,
    80283630, 80185392, 80087142, 79988881, 79890608, 79792323, 79694027, 79595719,
    79497399, 79399067, 79300724, 79202369, 79104002, 79005624, 78907234, 78808833,
    78710420, 78611995, 78513559, 78415111, 78316652, 78218181, 78119699, 78021205,
    77922700, 77824183, 77725655, 77627115, 77528564, 77430002, 77331428, 77232843,
    77134246, 77035638, 76937019, 76838389, 76739747, 76641094, 76542429, 76443754,
    76345067, 76246369, 76147660, 76048939, 75950207, 75851464, 75752710, 75653945,
    75555169, 75456382, 75357583, 75258773, 75159953, 75061121, 74962278, 74863425,
    74764560, 74665684, 74566797, 74467900, 74368991, 74270071, 74171141, 74072199,
    73973247, 73874284, 73775310, 73676325, 73577329, 73478322, 73379305, 73280277,
    73181238, 73082188, 72983128, 72884056, 72784975, 72685882, 72586779, 72487665,
    72388540, 72289405, 72190259, 72091102, 71991935, 71892757, 71793569, 71694370,
    71595161, 71495941, 71396710, 71297469, 71198218, 71098956, 70999684, 70900401,
    70801108, 70701804, 70602490, 70503165, 70403831, 70304485, 70205130, 70105764,
    70006388, 69907002, 69807605, 69708198, 69608781, 69509353, 69409915, 69310468,
    69211009, 69111541, 69012063, 68912574, 68813075, 68713567, 68614048, 68514519,
    68414980, 68315430, 68215871, 68116302, 68016723, 67917133, 67817534, 67717925,
    67618306, 67518677, 67419037, 67319388, 67219730, 67120061, 67020382, 66920694,
    66820995, 66721287, 66621569, 66521841, 66422104, 66322357, 66222599, 66122833,
    66023056, 65923270, 65823474, 65723668, 65623853, 65524028, 65424193, 65324349,
    65224495, 65124632, 65024759, 64924876, 64824984, 64725083, 64625172, 64525251,
    64425321, 64325381, 64225432, 64125474, 64025506, 63925528, 63825541, 63725545,
    63625540, 63525525, 63425501, 63325467, 63225424, 63125372, 63025311, 62925240,
    62825160, 62725071, 62624972, 62524865, 62424748, 62324622, 62224486, 62124342,
    62024189, 61924026, 61823854, 61723674, 61623484, 61523285, 61423077, 61322860,
    61222634, 61122399, 61022155, 60921902, 60821640, 60721369, 60621089, 60520800,
    60420502, 60320196, 60219880, 60119556, 60019223, 59918881, 59818530, 59718171,
    59617802, 59517425, 59417039, 59316645, 59216242, 59115830, 59015409, 58914979,
    58814541, 58714095, 58613639, 58513175, 58412703, 58312222, 58211732, 58111233,
    58010727, 57910211, 57809687, 57709155, 57608614, 57508065, 57407507, 57306941,
    57206366, 57105783, 57005191, 56904591, 56803983, 56703367, 56602742, 56502108,
    56401467, 56300817, 56200159, 56099492, 55998818, 55898135, 55797444, 55696744,
    55596037, 55495321, 55394597, 55293865, 55193125, 55092377, 54991620, 54890856,
    54790083, 54689303, 54588514, 54487718, 54386913, 54286100, 54185280, 54084451,
    53983614, 53882770, 53781917, 53681057, 53580189, 53479313, 53378429, 53277537,
    53176637, 53075730, 52974814, 52873891, 52772960, 52672022, 52571075, 52470121,
    52369160, 52268190, 52167213, 52066228, 51965235, 51864235, 51763227, 51662212,
    51561189, 51460158, 51359120, 51258074, 51157021, 51055960, 50954892, 50853816,
    50752733, 50651642, 50550544, 50449439, 50348326, 50247205, 50146077, 50044942,
    49943799, 49842650, 49741492, 49640328, 49539156, 49437977, 49336790, 49235597,
    49134396, 49033188, 48931972, 48830750, 48729520, 48628283, 48527039, 48425788,
    48324530, 48223264, 48121992, 48020712, 47919426, 47818132, 47716831, 47615523,
    47514209, 47412887, 47311558, 47210223, 47108880, 47007530, 46906174, 46804811,
    46703440, 46602063, 46500679, 46399289, 46297891, 46196487, 46095075, 45993657,
    45892233, 45790801, 45689363, 45587918, 45486466, 45385008, 45283543, 45182071,
    45080593, 44979108, 44877616, 44776118, 44674613, 44573102, 44471584, 44370060,
    44268529, 44166991, 44065447, 43963897, 43862340, 43760777, 43659207, 43557631,
    43456048, 43354459, 43252864, 43151262, 43049654, 42948039, 42846419, 42744791,
    42643158, 42541519, 42439873, 42338221, 42236562, 42134898, 42033227, 41931550,
    41829867, 41728178, 41626482, 41524781, 41423073, 41321360, 41219640, 41117914,
    41016182, 40914444, 40812700, 40710950, 40609194, 40507433, 40405665, 40303891,
    40202111, 40100326, 39998534, 39896737, 39794933, 39693124, 39591309, 39489488,
    39387662, 39285829, 39183991, 39082147, 38980298, 38878442, 38776581, 38674714,
    38572842, 38470964, 38369080, 38267190, 38165295, 38063394, 37961488, 37859576,
    37757659, 37655736, 37553807, 37451873, 37349933, 37247988, 37146038, 37044082,
    36942120, 36840153, 36738181, 36636203, 36534220, 36432231, 36330238, 36228238,
    36126234, 36024224, 35922209, 35820188, 35718163, 35616132, 35514096, 35412054,
    35310008, 35207956, 35105899, 35003837, 34901769, 34799697, 34697619, 34595537,
    34493449, 34391356, 34289258, 34187155, 34085047, 33982934, 33880817, 33778694,
    33676566, 33574433, 33472295, 33370152, 33268005, 33165852, 33063695, 32961533,
    32859365, 32757193, 32655017, 32552835, 32450649, 32348458, 32246262, 32144061,
    32041856, 31939646, 31837431, 31735212, 31632988, 31530759, 31428525, 31326287,
    31224045, 31121798, 31019546, 30917289, 30815028, 30712763, 30610493, 30508219,
    30405940, 30303656, 30201368, 30099076, 29996779, 29894478, 29792173, 29689863,
    29587548, 29485230, 29382907, 29280580, 29178248, 29075912, 28973572, 28871227,
    28768879, 28666526, 28564169, 28461807, 28359442, 28257072, 28154698, 28052320,
    27949938, 27847552, 27745162, 27642767, 27540369, 27437966, 27335560, 27233149,
    27130735, 27028316, 26925894, 26823467, 26721037, 26618602, 26516164, 26413722,
    26311276, 26208826, 26106372, 26003914, 25901453, 25798988, 25696519, 25594046,
    25491569, 25389089, 25286605, 25184117, 25081625, 24979130, 24876631, 24774129,
    24671623, 24569113, 24466599, 24364082, 24261562, 24159038, 24056510, 23953979,
    23851444, 23748906, 23646364, 23543819, 23441270, 23338718, 23236162, 23133603,
    23031041, 22928475, 22825906, 22723333, 22620757, 22518178, 22415596, 22313010,
    22210421, 22107828, 22005233, 21902634, 21800032, 21697426, 21594818, 21492206,
    21389592, 21286974, 21184353, 21081728, 20979101, 20876471, 20773837, 20671201,
    20568561, 20465919, 20363273, 20260624, 20157973, 20055318, 19952661, 19850000,
    19747337, 19644671, 19542002, 19439330, 19336655, 19233977, 19131297, 19028613,
    18925927, 18823238, 18720547, 18617852, 18515155, 18412455, 18309753, 18207047,
    18104339, 18001629, 17898915, 17796199, 17693481, 17590760, 17488036, 17385310,
    17282581, 17179849, 17077116, 16974379, 16871640, 16768899, 16666155, 16563409,
    16460660, 16357909, 16255155, 16152399, 16049641, 15946880, 15844117, 15741352,
    15638584, 15535814, 15433041, 15330267, 15227490, 15124711, 15021930, 14919146,
    14816361, 14713573, 14610783, 14507991, 14405196, 14302400, 14199601, 14096801,
    13993998, 13891193, 13788386, 13685578, 13582767, 13479954, 13377139, 13274322,
    13171504, 13068683, 12965860, 12863036, 12760209, 12657381, 12554551, 12451719,
    12348885, 12246050, 12143212, 12040373, 11937532, 11834689, 11731845, 11628998,
    11526151, 11423301, 11320450, 11217597, 11114742, 11011886, 10909028, 10806169,
    10703307, 10600445, 10497581, 10394715, 10291848, 10188979, 10086109, 9983237,
    9880364, 9777489, 9674613, 9571735, 9468856, 9365976, 9263094, 9160211,
    9057327, 8954441, 8851554, 8748666, 8645776, 8542885, 8439993, 8337099,
    8234205, 8131309, 8028412, 7925514, 7822614, 7719714, 7616812, 7513909,
    7411005, 7308100, 7205194, 7102287, 6999379, 6896470, 6793559, 6690648,
    6587736, 6484823, 6381909, 6278993, 6176077, 6073161, 5970243, 5867324,
    5764405, 5661484, 5558563, 5455641, 5352718, 5249794, 5146870, 5043945,
    4941019, 4838092, 4735165, 4632237, 4529308, 4426379, 4323449, 4220518,
    4117587, 4014655, 3911722, 3808789, 3705856, 3602922, 3499987, 3397052,
    3294116, 3191180, 3088243, 2985306, 2882368, 2779430, 2676492, 2573553,
    2470614, 2367675, 2264735, 2161795, 2058854, 1955913, 1852972, 1750031,
    1647089, 1544147, 1441205, 1338263, 1235320, 1132377, 1029435, 926492,
    823548, 720605, 617662, 514718, 411775, 308831, 205887, 102944,
    0, -102944, -205887, -308831, -411775, -514718, -617662, -720605,
    -823548, -926492, -1029435, -1132377, -1235320, -1338263, -1441205, -1544147,
    -1647089, -1750031, -1852972, -1955913, -2058854, -2161795, -2264735, -2367675,
    -2470614, -2573553, -2676492, -2779430, -2882368, -2985306, -3088243, -3191180,
    -3294116, -3397052, -3499987, -3602922, -3705856, -3808789, -3911722, -4014655,
    -4117587, -4220518, -4323449, -4426379, -4529308, -4632237, -4735165, -4838092,
    -4941019, -5043945, -5146870, -5249794, -5352718, -5455641, -5558563, -5661484,
    -5764405, -5867324, -5970243, -6073161, -6176077, -6278993, -6381909, -6484823,
    -6587736, -6690648, -6793559, -6896470, -6999379, -7102287, -7205194, -7308100,
    -7411005, -7513909, -7616812, -7719714, -7822614, -7925514, -8028412, -8131309,
    -8234205, -8337099, -8439993, -8542885, -8645776, -8748666, -8851554, -8954441,
    -9057327, -9160211, -9263094, -9365976, -9468856, -9571735, -9674613, -9777489,
    -9880364, -9983237, -10086109, -10188979, -10291848, -10394715, -10497581, -10600445,
    -10703307, -10806169, -10909028, -11011886, -11114742, -11217597, -11320450, -11423301,
    -11526151, -11628998, -11731845, -11834689, -11937532, -12040373, -12143212, -12246050,
    -12348885, -12451719, -12554551, -12657381, -12760209, -12863036, -12965860, -13068683,
    -13171504, -13274322, -13377139, -13479954, -13582767, -13685578, -13788386, -13891193,
    -13993998, -14096801, -14199601, -14302400, -14405196, -14507991, -14610783, -14713573,
    -14816361, -14919146, -15021930, -15124711, -15227490, -15330267, -15433041, -15535814,
    -15638584, -15741352, -15844117, -15946880, -16049641, -16152399, -16255155, -16357909,
    -16460660, -16563409, -16666155, -16768899, -16871640, -16974379, -17077116, -17179849,
    -17282581, -17385310, -17488036, -17590760, -17693481, -17796199, -17898915, -18001629,
    -18104339, -18207047, -18309753, -18412455, -18515155, -18617852, -18720547, -18823238,
    -18925927, -19028613, -19131297, -19233977, -19336655, -19439330, -19542002, -19644671,
    -19747337, -19850000, -19952661, -20055318, -20157973, -20260624, -20363273, -20465919,
    -20568561, -20671201, -20773837, -20876471, -20979101, -21081728, -21184353, -21286974,
    -21389592, -21492206, -21594818, -21697426, -21800032, -21902634, -22005233, -22107828,
    -22210421, -22313010, -22415596, -22518178, -22620757, -22723333, -22825906, -22928475,
    -23031041, -23133603, -23236162, -23338718, -23441270, -23543819, -23646364, -23748906,
    -23851444, -23953979, -24056510, -24159038, -24261562, -24364082, -24466599, -24569113,
    -24671623, -24774129, -24876631, -24979130, -25081625, -25184117, -25286605, -25389089,
    -25491569, -25594046, -25696519, -25798988, -25901453, -26003914, -26106372, -26208826,
    -26311276, -26413722, -26516164, -26618602, -26721037, -26823467, -26925894, -27028316,
    -27130735, -27233149, -27335560, -27437966, -27540369, -27642767, -27745162, -27847552,
    -27949938, -28052320, -28154698, -28257072, -28359442, -28461807, -28564169, -28666526,
    -28768879, -28871227, -28973572, -29075912, -29178248, -29280580, -29382907, -29485230,
    -29587548, -29689863, -29792173, -29894478, -29996779, -30099076, -30201368, -30303656,
    -30405940, -30508219, -30610493, -30712763, -30815028, -30917289, -31019546, -31121798,
    -31224045, -31326287, -31428525, -31530759, -31632988, -31735212, -31837431, -31939646,
    -32041856, -32144061, -32246262, -32348458, -32450649, -32552835, -32655017, -32757193,
    -32859365, -32961533, -33063695, -33165852, -33268005, -33370152, -33472295, -33574433,
    -33676566, -33778694, -33880817, -33982934, -34085047, -34187155, -34289258, -34391356,
    -34493449, -34595537, -34697619, -34799697, -34901769, -35003837, -35105899, -35207956,
    -35310008, -35412054, -35514096, -35616132, -35718163, -35820188, -35922209, -36024224,
    -36126234, -36228238, -36330238, -36432231, -36534220, -36636203, -36738181, -36840153,
    -36942120, -37044082, -37146038, -37247988, -37349933, -37451873, -37553807, -37655736,
    -37757659, -37859576, -37961488, -38063394, -38165295, -38267190, -38369080, -38470964,
    -38572842, -38674714, -38776581, -38878442, -38980298, -39082147, -39183991, -39285829,
    -39387662, -39489488, -39591309, -39693124, -39794933, -39896737, -39998534, -40100326,
    -40202111, -40303891, -40405665, -40507433, -40609194, -40710950, -40812700, -40914444,
    -41016182, -41117914, -41219640, -41321360, -41423073, -41524781, -41626482, -41728178,
    -41829867, -41931550, -42033227, -42134898, -42236562, -42338221, -42439873, -42541519,
    -42643158, -42744791, -42846419, -42948039, -43049654, -43151262, -43252864, -43354459,
    -43456048, -43557631, -43659207, -43760777, -43862340, -43963897, -44065447, -44166991,
    -44268529, -44370060, -44471584, -44573102, -44674613, -44776118, -44877616, -44979108,
    -45080593, -45182071, -45283543, -45385008, -45486466, -45587918, -45689363, -45790801,
    -45892233, -45993657, -46095075, -46196487, -46297891, -46399289, -46500679, -46602063,
    -46703440, -46804811, -46906174, -47007530, -47108880, -47210223, -47311558, -47412887,
    -47514209, -47615523, -47716831, -47818132, -47919426, -48020712, -48121992, -48223264,
    -48324530, -48425788, -48527039, -48628283, -48729520, -48830750, -48931972, -49033188,
    -49134396, -49235597, -49336790, -49437977, -49539156, -49640328, -49741492, -49842650,
    -49943799, -50044942, -50146077, -50247205, -50348326, -50449439, -50550544, -50651642,
    -50752733, -50853816, -50954892, -51055960, -51157021, -51258074, -51359120, -51460158,
    -51561189, -51662212, -51763227, -51864235, -51965235, -52066228, -52167213, -52268190,
    -52369160, -52470121, -52571075, -52672022, -52772960, -52873891, -52974814, -53075730,
    -53176637, -53277537, -53378429, -53479313, -53580189, -53681057, -53781917, -53882770,
    -53983614, -54084451, -54185280, -54286100, -54386913, -54487718, -54588514, -54689303,
    -54790083, -54890856, -54991620, -55092377, -55193125, -55293865, -55394597, -55495321,
    -55596037, -55696744, -55797444, -55898135, -55998818, -56099492, -56200159, -56300817,
    -56401467, -56502108, -56602742, -56703367, -56803983, -56904591, -57005191, -57105783,
    -57206366, -57306941, -57407507, -57508065, -57608614, -57709155, -57809687, -57910211,
    -58010727, -58111233, -58211732, -58312222, -58412703, -58513175, -58613639, -58714095,
    -58814541, -58914979, -59015409, -59115830, -59216242, -59316645, -59417039, -59517425,
    -59617802, -59718171, -59818530, -59918881, -60019223, -60119556, -60219880, -60320196,
    -60420502, -60520800, -60621089, -60721369, -60821640, -60921902, -61022155, -61122399,
    -61222634, -61322860, -61423077, -61523285, -61623484, -61723674, -61823854, -61924026,
    -62024189, -62124342, -62224486, -62324622, -62424748, -62524865, -62624972, -62725071,
    -62825160, -62925240, -63025311, -63125372, -63225424, -63325467, -63425501, -63525525,
    -63625540, -63725545, -63825541, -63925528, -64025506, -64125474, -64225432, -64325381,
    -64425321, -64525251, -64625172, -64725083, -64824984, -64924876, -65024759, -65124632,
    -65224495, -65324349, -65424193, -65524028, -65623853, -65723668, -65823474, -65923270,
    -66023056, -66122833, -66222599, -66322357, -66422104, -66521841, -66621569, -66721287,
    -66820995, -66920694, -67020382, -67120061, -67219730, -67319388, -67419037, -67518677,
    -67618306, -67717925, -67817534, -67917133, -68016723, -68116302, -68215871, -68315430,
    -68414980, -68514519, -68614048, -68713567, -68813075, -68912574, -69012063, -69111541,
    -69211009, -69310468, -69409915, -69509353, -69608781, -69708198, -69807605, -69907002,
    -70006388, -70105764, -70205130, -70304485, -70403831, -70503165, -70602490, -70701804,
    -70801108, -70900401, -70999684, -71098956, -71198218, -71297469, -71396710, -71495941,
    -71595161, -71694370, -71793569, -71892757, -71991935, -72091102, -72190259, -72289405,
    -72388540, -72487665, -72586779, -72685882, -72784975, -72884056, -72983128, -73082188,
    -73181238, -73280277, -73379305, -73478322, -73577329, -73676325, -73775310, -73874284,
    -73973247, -74072199, -74171141, -74270071, -74368991, -74467900, -74566797, -74665684,
    -74764560, -74863425, -74962278, -75061121, -75159953, -75258773, -75357583, -75456382,
    -75555169, -75653945, -75752710, -75851464, -75950207, -76048939, -76147660, -76246369,
    -76345067, -76443754, -76542429, -76641094, -76739747, -76838389, -76937019, -77035638,
    -77134246, -77232843, -77331428, -77430002, -77528564, -77627115, -77725655, -77824183,
    -77922700, -78021205, -78119699, -78218181, -78316652, -78415111, -78513559, -78611995,
    -78710420, -78808833, -78907234, -79005624, -79104002, -79202369, -79300724, -79399067,
    -79497399, -79595719, -79694027, -79792323, -79890608, -79988881, -80087142, -80185392,
    -80283630, -80381855, -80480069, -80578272, -80676462, -80774641, -80872807, -80970962,
    -81069105, -81167236, -81265355, -81363462, -81461557, -81559640, -81657711, -81755770,
    -81853817, -81951852, -82049875, -82147886, -82245884, -82343871, -82441846, -82539808,
    -82637759, -82735697, -82833623, -82931536, -83029438, -83127328, -83225205, -83323070,
    -83420922, -83518763, -83616591, -83714407, -83812210, -83910002, -84007780, -84105547,
    -84203301, -84301043, -84398772, -84496489, -84594194, -84691886, -84789565, -84887232,
    -84984887, -85082529, -85180159, -85277776, -85375381, -85472973, -85570552, -85668119,
    -85765673, -85863215, -85960744, -86058260, -86155764, -86253255, -86350734, -86448199,
    -86545652, -86643093, -86740520, -86837935, -86935337, -87032726, -87130102, -87227466,
    -87324817, -87422155, -87519480, -87616792, -87714091, -87811377, -87908651, -88005911,
    -88103159, -88200394, -88297615, -88394824, -88492020, -88589202, -88686372, -88783529,
    -88880672, -88977803, -89074920, -89172024, -89269115, -89366194, -89463258, -89560310,
    -89657349, -89754374, -89851386, -89948385, -90045371, -90142344, -90239303, -90336249,
    -90433181, -90530101, -90627007, -90723900, -90820779, -90917645, -91014498, -91111337,
    -91208163, -91304975, -91401774, -91498560, -91595332, -91692091, -91788836, -91885568,
    -91982286, -92078991, -92175682, -92272359, -92369023, -92465674, -92562310, -92658934,
    -92755543, -92852139, -92948721, -93045290, -93141845, -93238386, -93334914, -93431427,
    -93527927, -93624414, -93720886, -93817345, -93913790, -94010221, -94106638, -94203042,
    -94299431, -94395807, -94492169, -94588517, -94684851, -94781171, -94877477, -94973769,
    -95070047, -95166312, -95262562, -95358798, -95455020, -95551229, -95647423, -95743603,
    -95839769, -95935921, -96032059, -96128182, -96224292, -96320387, -96416468, -96512535,
    -96608588, -96704627, -96800651, -96896661, -96992657, -97088639, -97184606, -97280560,
    -97376498, -97472423, -97568333, -97664229, -97760110, -97855977, -97951830, -98047668,
    -98143492, -98239301, -98335096, -98430877, -98526643, -98622394, -98718131, -98813854,
    -98909562, -99005255, -99100934, -99196598, -99292248, -99387883, -99483503, -99579109,
    -99674700, -99770277, -99865839, -99961386, -100056918, -100152436, -100247939, -100343427,
    -100438901, -100534360, -100629804, -100725233, -100820647, -100916047, -101011431, -101106801,
    -101202156, -101297496, -101392821, -101488132, -101583427, -101678707, -101773973, -101869223,
    -101964459, -102059679, -102154885, -102250075, -102345251, -102440411, -102535556, -102630687,
    -102725802, -102820902, -102915987, -103011056, -103106111, -103201150, -103296175, -103391184,
    -103486178, -103581156, -103676120, -103771068, -103866001, -103960919, -104055821, -104150708,
    -104245580, -104340436, -104435277, -104530103, -104624913, -104719708, -104814488, -104909252,
    -105004000, -105098734, -105193452, -105288154, -105382841, -105477512, -105572168, -105666808,
    -105761433, -105856042, -105950636, -106045214, -106139776, -106234323, -106328854, -106423370,
    -106517870, -106612354, -106706823, -106801276, -106895713, -106990134, -107084540, -107178930,
    -107273304, -107367663, -107462005, -107556332, -107650643, -107744939, -107839218, -107933481,
    -108027729, -108121961, -108216177, -108310377, -108404561, -108498729, -108592881, -108687017,
    -108781137, -108875241, -108969329, -109063401, -109157457, -109251497, -109345521, -109439529,
    -109533521, -109627497, -109721456, -109815400, -109909327, -110003238, -110097133, -110191011,
    -110284874, -110378720, -110472550, -110566364, -110660162, -110753943, -110847708, -110941457,
    -111035189, -111128905, -111222605, -111316288, -111409955, -111503606, -111597240, -111690858,
    -111784459, -111878044, -111971612, -112065164, -112158700, -112252219, -112345721, -112439207,
    -112532677, -112626129, -112719566, -112812986, -112906389, -112999775, -113093145, -113186498,
    -113279835, -113373155, -113466458, -113559745, -113653015, -113746268, -113839505, -113932724,
    -114025927, -114119114, -114212283, -114305436, -114398572, -114491691, -114584793, -114677878,
    -114770946, -114863998, -114957033, -115050050, -115143051, -115236035, -115329002, -115421952,
    -115514885, -115607801, -115700700, -115793582, -115886447, -115979295, -116072126, -116164940,
    -116257737, -116350516, -116443279, -116536024, -116628753, -116721464, -116814158, -116906834,
    -116999494, -117092136, -117184762, -117277369, -117369960, -117462533, -117555090, -117647628,
    -117740150, -117832654, -117925141, -118017611, -118110063, -118202498, -118294915, -118387315,
    -118479698, -118572063, -118664411, -118756741, -118849054, -118941349, -119033627, -119125888,
    -119218130, -119310356, -119402563, -119494754, -119586926, -119679081, -119771219, -119863339,
    -119955441, -120047525, -120139592, -120231642, -120323673, -120415687, -120507683, -120599662,
    -120691622, -120783565, -120875490, -120967398, -121059287, -121151159, -121243013, -121334849,
    -121426668, -121518468, -121610251, -121702015, -121793762, -121885491, -121977202, -122068895,
    -122160570, -122252227, -122343866, -122435488, -122527091, -122618676, -122710243, -122801792,
    -122893323, -122984836, -123076331, -123167807, -123259266, -123350706, -123442129, -123533533,
    -123624919, -123716287, -123807636, -123898968, -123990281, -124081576, -124172853, -124264111,
    -124355351, -124446573, -124537777, -124628962, -124720129, -124811278, -124902408, -124993520,
    -125084613, -125175688, -125266745, -125357783, -125448803, -125539804, -125630787, -125721752,
    -125812698, -125903625, -125994534, -126085424, -126176296, -126267150, -126357984, -126448800,
    -126539598, -126630377, -126721137, -126811879, -126902602, -126993306, -127083992, -127174659,
    -127265307, -127355937, -127446548, -127537140, -127627713, -127718268, -127808804, -127899321,
    -127989819, -128080298, -128170759, -128261200, -128351623, -128442027, -128532412, -128622778,
    -128713125, -128803454, -128893763, -128984054, -129074325, -129164577, -129254811, -129345025,
    -129435221, -129525397, -129615554, -129705693, -129795812, -129885912, -129975993, -130066055,
    -130156098, -130246121, -130336126, -130426111, -130516077, -130606024, -130695952, -130785860,
    -130875750, -130965620, -131055470, -131145302, -131235114, -131324907, -131414680, -131504435,
    -131594170, -131683885, -131773581, -131863258, -131952916, -132042554, -132132172, -132221771,
    -132311351, -132400911, -132490452, -132579973, -132669475, -132758957, -132848420, -132937863,
    -133027287, -133116691, -133206076, -133295441, -133384786, -133474112, -133563418, -133652704,
    -133741971, -133831218, -133920446, -134009653, -134098841, -134188010, -134277158, -134366287,
    -134455396, -134544485, -134633555, -134722605, -134811634, -134900645, -134989635, -135078605,
    -135167556, -135256486, -135345397, -135434288, -135523159, -135612010, -135700841, -135789652,
    -135878443, -135967214, -136055965, -136144696, -136233407, -136322098, -136410770, -136499420,
    -136588051, -136676662, -136765253, -136853823, -136942374, -137030904, -137119414, -137207904,
    -137296374, -137384824, -137473253, -137561662, -137650051, -137738420, -137826768, -137915097,
    -138003405, -138091692, -138179959, -138268206, -138356433, -138444639, -138532825, -138620991,
    -138709136, -138797261, -138885365, -138973449, -139061513, -139149556, -139237578, -139325580,
    -139413562, -139501523, -139589464, -139677384, -139765283, -139853162, -139941021, -140028859,
    -140116676, -140204472, -140292248, -140380004, -140467738, -140555453, -140643146, -140730819,
    -140818471, -140906102, -140993713, -141081302, -141168872, -141256420, -141343947, -141431454,
    -141518940, -141606405, -141693850, -141781273, -141868676, -141956058, -142043418, -142130758,
    -142218078, -142305376, -142392653, -142479909, -142567145, -142654359, -142741553, -142828725,
    -142915876, -143003007, -143090116, -143177205, -143264272, -143351318, -143438343, -143525347,
    -143612330, -143699292, -143786233, -143873152, -143960050, -144046928, -144133784, -144220618,
    -144307432, -144394224, -144480995, -144567745, -144654474, -144741181, -144827867, -144914532,
    -145001176, -145087798, -145174399, -145260978, -145347536, -145434073, -145520588, -145607082,
    -145693554, -145780005, -145866435, -145952843, -146039230, -146125595, -146211939, -146298261,
    -146384562, -146470841, -146557099, -146643335, -146729549, -146815742, -146901914, -146988063,
    -147074192, -147160298, -147246383, -147332446, -147418488, -147504508, -147590506, -147676482,
    -147762437, -147848370, -147934281, -148020171, -148106039, -148191884, -148277709, -148363511,
    -148449292, -148535050, -148620787, -148706502, -148792195, -148877867, -148963516, -149049143,
    -149134749, -149220332, -149305894, -149391434, -149476952, -149562447, -149647921, -149733373,
    -149818802, -149904210, -149989596, -150074959, -150160301, -150245620, -150330918, -150416193,
    -150501446, -150586677, -150671886, -150757072, -150842237, -150927379, -151012499, -151097597,
    -151182673, -151267726, -151352757, -151437766, -151522753, -151607717, -151692659, -151777579,
    -151862477, -151947352, -152032204, -152117035, -152201843, -152286629, -152371392, -152456133,
    -152540851, -152625547, -152710221, -152794872, -152879500, -152964106, -153048690, -153133251,
    -153217790, -153302306, -153386799, -153471270, -153555719, -153640145, -153724548, -153808928,
    -153893286, -153977622, -154061934, -154146224, -154230492, -154314737, -154398959, -154483158,
    -154567334, -154651488, -154735619, -154819728, -154903813, -154987876, -155071916, -155155933,
    -155239928, -155323899, -155407848, -155491774, -155575677, -155659557, -155743414, -155827248,
    -155911060, -155994848, -156078614, -156162356, -156246076, -156329772, -156413446, -156497097,
    -156580724, -156664329, -156747910, -156831469, -156915004, -156998517, -157082006, -157165472,
    -157248915, -157332335, -157415732, -157499105, -157582456, -157665783, -157749087, -157832368,
    -157915626, -157998860, -158082071, -158165259, -158248424, -158331565, -158414684, -158497778,
    -158580850, -158663898, -158746923, -158829925, -158912903, -158995858, -159078789, -159161697,
    -159244582, -159327443, -159410281, -159493095, -159575886, -159658653, -159741397, -159824118,
    -159906814, -159989488, -160072138, -160154764, -160237367, -160319946, -160402502, -160485034,
    -160567542, -160650027, -160732488, -160814926, -160897340, -160979730, -161062096, -161144439,
    -161226759, -161309054, -161391326, -161473574, -161555798, -161637999, -161720175, -161802328,
    -161884457, -161966563, -162048644, -162130702, -162212736, -162294746, -162376732, -162458694,
    -162540633, -162622547, -162704437, -162786304, -162868147, -162949965, -163031760, -163113531,
    -163195278, -163277001, -163358699, -163440374, -163522025, -163603651, -163685254, -163766833,
    -163848387, -163929917, -164011424, -164092906, -164174364, -164255797, -164337207, -164418593,
    -164499954, -164581291, -164662604, -164743893, -164825157, -164906397, -164987613, -165068805,
    -165149973, -165231116, -165312235, -165393329, -165474399, -165555445, -165636467, -165717464,
    -165798437, -165879385, -165960309, -166041209, -166122084, -166202935, -166283761, -166364563,
    -166445340, -166526093, -166606822, -166687526, -166768205, -166848860, -166929490, -167010096,
    -167090677, -167171234, -167251766, -167332274, -167412756, -167493215, -167573648, -167654057,
    -167734442, -167814801, -167895136, -167975447, -168055732, -168135993, -168216229, -168296440,
    -168376627, -168456789, -168536926, -168617038, -168697126, -168777189, -168857227, -168937240,
    -169017228, -169097191, -169177130, -169257043, -169336932, -169416796, -169496635, -169576449,
    -169656238, -169736002, -169815741, -169895455, -169975144, -170054808, -170134447, -170214061,
    -170293651, -170373215, -170452754, -170532267, -170611756, -170691220, -170770659, -170850072,
    -170929461, -171008824, -171088162, -171167475, -171246763, -171326025, -171405263, -171484475,
    -171563662, -171642824, -171721960, -171801071, -171880157, -171959218, -172038253, -172117263,
    -172196248, -172275208, -172354142, -172433051, -172511934, -172590792, -172669625, -172748432,
    -172827214, -172905970, -172984701, -173063407, -173142087, -173220742, -173299371, -173377975,
    -173456553, -173535105, -173613633, -173692134, -173770610, -173849061, -173927486, -174005885,
    -174084259, -174162607, -174240930, -174319227, -174397498, -174475744, -174553964, -174632158,
    -174710327, -174788470, -174866587, -174944678, -175022744, -175100784, -175178799, -175256787,
    -175334750, -175412687, -175490598, -175568484, -175646343, -175724177, -175801985, -175879767,
    -175957523, -176035253, -176112958, -176190636, -176268289, -176345915, -176423516, -176501091,
    -176578640, -176656163, -176733659, -176811130, -176888575, -176965994, -177043387, -177120754,
    -177198094, -177275409, -177352698, -177429960, -177507197, -177584407, -177661591, -177738749,
    -177815881, -177892987, -177970067, -178047120, -178124148, -178201149, -178278123, -178355072,
    -178431995, -178508891, -178585761, -178662604, -178739422, -178816213, -178892978, -178969716,
    -179046428, -179123114, -179199774, -179276407, -179353014, -179429594, -179506148, -179582676,
    -179659177, -179735652, -179812100, -179888522, -179964917, -180041286, -180117629, -180193945,
    -180270234, -180346497, -180422734, -180498944, -180575127, -180651284, -180727414, -180803518,
    -180879595, -180955645, -181031669, -181107667, -181183637, -181259581, -181335499, -181411389,
    -181487253, -181563090, -181638901, -181714685, -181790442, -181866172, -181941876, -182017553,
    -182093203, -182168827, -182244423, -182319993, -182395536, -182471052, -182546541, -182622004,
    -182697439, -182772848, -182848230, -182923585, -182998913, -183074214, -183149488, -183224735,
    -183299956, -183375149, -183450315, -183525455, -183600567, -183675653, -183750711, -183825742,
    -183900747, -183975724, -184050674, -184125597, -184200494, -184275363, -184350204, -184425019,
    -184499807, -184574567, -184649301, -184724007, -184798686, -184873338, -184947963, -185022560,
    -185097131, -185171674, -185246189, -185320678, -185395139, -185469573, -185543980, -185618360,
    -185692712, -185767037, -185841334, -185915605, -185989848, -186064063, -186138251, -186212412,
    -186286546, -186360652, -186434730, -186508781, -186582805, -186656802, -186730770, -186804712,
    -186878626, -186952512, -187026371, -187100203, -187174007, -187247783, -187321532, -187395253,
    -187468947, -187542613, -187616252, -187689863, -187763446, -187837002, -187910530, -187984031,
    -188057504, -188130949, -188204366, -188277756, -188351119, -188424453, -188497760, -188571039,
    -188644290, -188717514, -188790710, -188863878, -188937018, -189010131, -189083215, -189156272,
    -189229301, -189302303, -189375276, -189448222, -189521139, -189594029, -189666891, -189739725,
    -189812531, -189885309, -189958060, -190030782, -190103477, -190176143, -190248782, -190321392,
    -190393975, -190466529, -190539056, -190611554, -190684025, -190756467, -190828881, -190901268,
    -190973626, -191045956, -191118258, -191190532, -191262778, -191334995, -191407185, -191479346,
    -191551480, -191623585, -191695662, -191767710, -191839731, -191911723, -191983687, -192055623,
    -192127530, -192199410, -192271261, -192343084, -192414878, -192486644, -192558382, -192630092,
    -192701773, -192773426, -192845050, -192916646, -192988214, -193059754, -193131265, -193202747,
    -193274202, -193345627, -193417025, -193488394, -193559734, -193631046, -193702329, -193773585,
    -193844811, -193916009, -193987179, -194058319, -194129432, -194200516, -194271571, -194342598,
    -194413596, -194484566, -194555506, -194626419, -194697303, -194768158, -194838984, -194909782,
    -194980551, -195051291, -195122003, -195192686, -195263341, -195333966, -195404563, -195475131,
    -195545671, -195616182, -195686663, -195757117, -195827541, -195897936, -195968303, -196038641,
    -196108950, -196179230, -196249482, -196319704, -196389898, -196460063, -196530198, -196600305,
    -196670384, -196740433, -196810453, -196880444, -196950406, -197020340, -197090244, -197160119,
    -197229966, -197299783, -197369571, -197439331, -197509061, -197578762, -197648435, -197718078,
    -197787692, -197857277, -197926832, -197996359, -198065857, -198135325, -198204765, -198274175,
    -198343556, -198412908, -198482230, -198551524, -198620788, -198690023, -198759229, -198828406,
    -198897553, -198966671, -199035760, -199104820, -199173850, -199242851, -199311823, -199380765,
    -199449678, -199518562, -199587417, -199656242, -199725037, -199793804, -199862541, -199931248,
    -199999926, -200068575, -200137194, -200205784, -200274345, -200342876, -200411377, -200479849,
    -200548292, -200616705, -200685088, -200753443, -200821767, -200890062, -200958327, -201026563,
    -201094770, -201162946, -201231094, -201299211, -201367299, -201435357, -201503386, -201571385,
    -201639355, -201707295, -201775205, -201843085, -201910936, -201978757, -202046548, -202114310,
    -202182042, -202249744, -202317416, -202385059, -202452672, -202520255, -202587809, -202655332,
    -202722826, -202790290, -202857724, -202925128, -202992503, -203059847, -203127162, -203194447,
    -203261702, -203328927, -203396122, -203463288, -203530423, -203597528, -203664604, -203731649,
    -203798665, -203865650, -203932606, -203999532, -204066427, -204133293, -204200128, -204266934,
    -204333709, -204400455, -204467170, -204533856, -204600511, -204667136, -204733731, -204800296,
    -204866831, -204933335, -204999810, -205066254, -205132669, -205199053, -205265407, -205331730,
    -205398024, -205464287, -205530520, -205596723, -205662896, -205729038, -205795150, -205861232,
    -205927284, -205993305, -206059296, -206125257, -206191187, -206257087, -206322957, -206388796,
    -206454605, -206520384, -206586132, -206651850, -206717538, -206783195, -206848821, -206914418,
    -206979983, -207045519, -207111024, -207176498, -207241942, -207307356, -207372739, -207438091,
    -207503414, -207568705, -207633966, -207699197, -207764396, -207829566, -207894705, -207959813,
    -208024891, -208089938, -208154954, -208219940, -208284895, -208349820, -208414714, -208479577,
    -208544410, -208609212, -208673983, -208738723, -208803433, -208868112, -208932761, -208997379,
    -209061966, -209126522, -209191047, -209255542, -209320006, -209384439, -209448842, -209513213,
    -209577554, -209641864, -209706143, -209770391, -209834609, -209898795, -209962951, -210027076,
    -210091170, -210155233, -210219265, -210283266, -210347236, -210411176, -210475084, -210538961,
    -210602808, -210666623, -210730408, -210794161, -210857884, -210921575, -210985236, -211048865,
    -211112464, -211176031, -211239568, -211303073, -211366547, -211429990, -211493402, -211556783,
    -211620133, -211683451, -211746739, -211809995, -211873221, -211936415, -211999578, -212062709,
    -212125810, -212188879, -212251917, -212314924, -212377900, -212440844, -212503758, -212566640,
    -212629490, -212692310, -212755098, -212817855, -212880580, -212943275, -213005937, -213068569,
    -213131169, -213193738, -213256276, -213318782, -213381257, -213443700, -213506112, -213568493,
    -213630842, -213693160, -213755447, -213817702, -213879925, -213942117, -214004278, -214066407,
    -214128505, -214190571, -214252605, -214314609, -214376580, -214438520, -214500429, -214562306,
    -214624151, -214685965, -214747748, -214809498, -214871218, -214932905, -214994561, -215056185,
    -215117778, -215179339, -215240869, -215302366, -215363832, -215425267, -215486670, -215548041,
    -215609380, -215670688, -215731964, -215793208, -215854420, -215915601, -215976750, -216037867,
    -216098952, -216160006, -216221028, -216282018, -216342976, -216403903, -216464797, -216525660,
    -216586491, -216647290, -216708057, -216768793, -216829496, -216890168, -216950807, -217011415,
    -217071991, -217132535, -217193047, -217253527, -217313975, -217374391, -217434775, -217495127,
    -217555448, -217615736, -217675992, -217736216, -217796408, -217856568, -217916697, -217976793,
    -218036857, -218096889, -218156888, -218216856, -218276792, -218336695, -218396567, -218456406,
    -218516213, -218575988, -218635731, -218695442, -218755121, -218814767, -218874381, -218933964,
    -218993513, -219053031, -219112516, -219171970, -219231391, -219290779, -219350136, -219409460,
    -219468752, -219528012, -219587239, -219646434, -219705597, -219764728, -219823826, -219882892,
    -219941925, -220000926, -220059895, -220118832, -220177736, -220236607, -220295447, -220354254,
    -220413028, -220471770, -220530480, -220589157, -220647802, -220706414, -220764994, -220823541,
    -220882056, -220940539, -220998989, -221057406, -221115791, -221174143, -221232463, -221290751,
    -221349006, -221407228, -221465417, -221523575, -221581699, -221639791, -221697850, -221755877,
    -221813871, -221871833, -221929762, -221987658, -222045522, -222103353, -222161151, -222218916,
    -222276649, -222334350, -222392017, -222449652, -222507254, -222564823, -222622360, -222679864,
    -222737335, -222794774, -222852179, -222909552, -222966892, -223024199, -223081474, -223138716,
    -223195925, -223253101, -223310244, -223367354, -223424432, -223481476, -223538488, -223595467,
    -223652413, -223709326, -223766206, -223823054, -223879868, -223936650, -223993398, -224050114,
    -224106797, -224163446, -224220063, -224276647, -224333198, -224389715, -224446200, -224502652,
    -224559071, -224615456, -224671809, -224728129, -224784415, -224840669, -224896889, -224953077,
    -225009231, -225065352, -225121440, -225177495, -225233517, -225289506, -225345462, -225401384,
    -225457274, -225513130, -225568953, -225624743, -225680499, -225736223, -225791913, -225847570,
    -225903194, -225958785, -226014342, -226069866, -226125357, -226180815, -226236239, -226291630,
    -226346988, -226402313, -226457604, -226512862, -226568087, -226623278, -226678436, -226733561,
    -226788652, -226843710, -226898735, -226953726, -227008684, -227063608, -227118499, -227173357,
    -227228181, -227282972, -227337729, -227392453, -227447144, -227501801, -227556425, -227611015,
    -227665572, -227720095, -227774584, -227829041, -227883463, -227937853, -227992208, -228046530,
    -228100819, -228155074, -228209296, -228263483, -228317638, -228371759, -228425846, -228479899,
    -228533919, -228587906, -228641859, -228695778, -228749663, -228803515, -228857333, -228911118,
    -228964869, -229018586, -229072270, -229125920, -229179536, -229233118, -229286667, -229340182,
    -229393663, -229447111, -229500525, -229553905, -229607251, -229660564, -229713842, -229767087,
    -229820298, -229873476, -229926619, -229979729, -230032805, -230085847, -230138856, -230191830,
    -230244771, -230297677, -230350550, -230403389, -230456194, -230508965, -230561703, -230614406,
    -230667075, -230719711, -230772313, -230824880, -230877414, -230929914, -230982380, -231034811,
    -231087209, -231139573, -231191903, -231244199, -231296461, -231348689, -231400882, -231453042,
    -231505168, -231557260, -231609317, -231661341, -231713330, -231765286, -231817207, -231869094,
    -231920948, -231972767, -232024552, -232076302, -232128019, -232179702, -232231350, -232282964,
    -232334544, -232386090, -232437602, -232489080, -232540523, -232591932, -232643307, -232694648,
    -232745954, -232797227, -232848465, -232899668, -232950838, -233001973, -233053074, -233104141,
    -233155174, -233206172, -233257136, -233308065, -233358960, -233409821, -233460648, -233511440,
    -233562198, -233612922, -233663611, -233714266, -233764886, -233815473, -233866024, -233916542,
    -233967025, -234017473, -234067887, -234118267, -234168612, -234218923, -234269199, -234319441,
    -234369649, -234419822, -234469960, -234520064, -234570134, -234620169, -234670169, -234720135,
    -234770067, -234819964, -234869826, -234919654, -234969447, -235019206, -235068930, -235118620,
    -235168275, -235217896, -235267482, -235317033, -235366550, -235416032, -235465479, -235514892,
    -235564270, -235613614, -235662923, -235712197, -235761436, -235810641, -235859811, -235908947,
    -235958048, -236007114, -236056145, -236105142, -236154104, -236203031, -236251924, -236300782,
    -236349605, -236398393, -236447146, -236495865, -236544549, -236593198, -236641812, -236690392,
    -236738937, -236787447, -236835922, -236884362, -236932767, -236981138, -237029474, -237077775,
    -237126041, -237174272, -237222468, -237270629, -237318756, -237366847, -237414904, -237462926,
    -237510913, -237558864, -237606781, -237654663, -237702510, -237750323, -237798100, -237845842,
    -237893549, -237941221, -237988858, -238036461, -238084028, -238131560, -238179057, -238226519,
    -238273946, -238321338, -238368695, -238416017, -238463304, -238510556, -238557773, -238604954,
    -238652101, -238699212, -238746289, -238793330, -238840336, -238887307, -238934243, -238981144,
    -239028009, -239074839, -239121635, -239168395, -239215120, -239261809, -239308464, -239355083,
    -239401668, -239448216, -239494730, -239541209, -239587652, -239634060, -239680433, -239726770,
    -239773073, -239819340, -239865571, -239911768, -239957929, -240004055, -240050146, -240096201,
    -240142221, -240188206, -240234155, -240280069, -240325948, -240371791, -240417599, -240463372,
    -240509109, -240554811, -240600477, -240646108, -240691704, -240737264, -240782789, -240828279,
    -240873733, -240919152, -240964535, -241009883, -241055195, -241100472, -241145713, -241190919,
    -241236090, -241281225, -241326325, -241371389, -241416417, -241461410, -241506368, -241551290,
    -241596176, -241641027, -241685843, -241730623, -241775367, -241820076, -241864749, -241909387,
    -241953989, -241998555, -242043086, -242087581, -242132041, -242176465, -242220854, -242265207,
    -242309524, -242353805, -242398051, -242442262, -242486436, -242530575, -242574679, -242618746,
    -242662778, -242706774, -242750735, -242794660, -242838549, -242882402, -242926220, -242970002,
    -243013748, -243057459, -243101134, -243144773, -243188376, -243231944, -243275475, -243318971,
    -243362431, -243405856, -243449244, -243492597, -243535914, -243579195, -243622441, -243665650,
    -243708824, -243751961, -243795063, -243838130, -243881160, -243924154, -243967113, -244010035,
    -244052922, -244095773, -244138588, -244181367, -244224110, -244266817, -244309489, -244352124,
    -244394723, -244437287, -244479814, -244522306, -244564762, -244607181, -244649565, -244691913,
    -244734224, -244776500, -244818740, -244860944, -244903111, -244945243, -244987339, -245029398,
    -245071422, -245113409, -245155361, -245197276, -245239156, -245280999, -245322806, -245364578,
    -245406313, -245448012, -245489675, -245531301, -245572892, -245614447, -245655965, -245697447,
    -245738894, -245780304, -245821677, -245863015, -245904317, -245945582, -245986811, -246028005,
    -246069161, -246110282, -246151367, -246192415, -246233427, -246274403, -246315343, -246356246,
    -246397113, -246437944, -246478739, -246519497, -246560220, -246600906, -246641555, -246682169,
    -246722746, -246763287, -246803791, -246844260, -246884692, -246925087, -246965447, -247005770,
    -247046056, -247086307, -247126521, -247166698, -247206840, -247246945, -247287013, -247327045,
    -247367041, -247407001, -247446924, -247486811, -247526661, -247566475, -247606252, -247645993,
    -247685698, -247725366, -247764998, -247804594, -247844152, -247883675, -247923161, -247962611,
    -248002024, -248041400, -248080740, -248120044, -248159311, -248198542, -248237736, -248276894,
    -248316015, -248355099, -248394147, -248433159, -248472134, -248511073, -248549974, -248588840,
    -248627669, -248666461, -248705217, -248743936, -248782618, -248821264, -248859874, -248898446,
    -248936982, -248975482, -249013945, -249052371, -249090761, -249129114, -249167430, -249205710,
    -249243953, -249282160, -249320329, -249358462, -249396559, -249434619, -249472642, -249510628,
    -249548578, -249586491, -249624367, -249662207, -249700009, -249737776, -249775505, -249813198,
    -249850854, -249888473, -249926055, -249963601, -250001110, -250038582, -250076017, -250113416,
    -250150778, -250188103, -250225391, -250262642, -250299857, -250337035, -250374176, -250411280,
    -250448347, -250485378, -250522372, -250559328, -250596248, -250633132, -250669978, -250706787,
    -250743560, -250780295, -250816994, -250853656, -250890281, -250926869, -250963420, -250999935,
    -251036412, -251072852, -251109256, -251145622, -251181952, -251218245, -251254501, -251290719,
    -251326901, -251363046, -251399154, -251435225, -251471259, -251507256, -251543216, -251579139,
    -251615025, -251650874, -251686686, -251722461, -251758199, -251793900, -251829564, -251865191,
    -251900781, -251936333, -251971849, -252007328, -252042769, -252078174, -252113541, -252148872,
    -252184165, -252219421, -252254640, -252289822, -252324967, -252360075, -252395146, -252430179,
    -252465176, -252500135, -252535057, -252569943, -252604790, -252639601, -252674375, -252709111,
    -252743810, -252778473, -252813098, -252847685, -252882236, -252916749, -252951225, -252985664,
    -253020066, -253054431, -253088758, -253123048, -253157301, -253191517, -253225695, -253259836,
    -253293940, -253328007, -253362036, -253396028, -253429983, -253463901, -253497781, -253531624,
    -253565430, -253599199, -253632930, -253666624, -253700280, -253733900, -253767482, -253801026,
    -253834534, -253868004, -253901436, -253934832, -253968189, -254001510, -254034793, -254068039,
    -254101248, -254134419, -254167553, -254200649, -254233708, -254266730, -254299714, -254332661,
    -254365570, -254398442, -254431277, -254464074, -254496834, -254529556, -254562241, -254594888,
    -254627499, -254660071, -254692606, -254725104, -254757564, -254789987, -254822372, -254854720,
    -254887030, -254919303, -254951538, -254983736, -255015896, -255048019, -255080105, -255112152,
    -255144163, -255176135, -255208071, -255239968, -255271829, -255303651, -255335436, -255367184,
    -255398894, -255430566, -255462201, -255493798, -255525358, -255556880, -255588365, -255619811,
    -255651221, -255682593, -255713927, -255745223, -255776482, -255807703, -255838887, -255870033,
    -255901142, -255932212, -255963246, -255994241, -256025199, -256056119, -256087002, -256117847,
    -256148654, -256179423, -256210155, -256240849, -256271506, -256302125, -256332706, -256363249,
    -256393755, -256424223, -256454653, -256485046, -256515401, -256545718, -256575997, -256606239,
    -256636443, -256666609, -256696738, -256726828, -256756881, -256786896, -256816874, -256846814,
    -256876715, -256906579, -256936406, -256966194, -256995945, -257025658, -257055333, -257084970,
    -257114570, -257144132, -257173656, -257203142, -257232590, -257262000, -257291373, -257320708,
    -257350004, -257379263, -257408485, -257437668, -257466813, -257495921, -257524991, -257554023,
    -257583017, -257611973, -257640891, -257669771, -257698614, -257727418, -257756185, -257784914,
    -257813604, -257842257, -257870872, -257899449, -257927988, -257956490, -257984953, -258013378,
    -258041766, -258070115, -258098426, -258126700, -258154935, -258183133, -258211293, -258239414,
    -258267498, -258295544, -258323551, -258351521, -258379453, -258407346, -258435202, -258463020,
    -258490799, -258518541, -258546245, -258573910, -258601538, -258629127, -258656679, -258684192,
    -258711668, -258739105, -258766504, -258793866, -258821189, -258848474, -258875721, -258902930,
    -258930101, -258957234, -258984329, -259011385, -259038404, -259065384, -259092327, -259119231,
    -259146097, -259172925, -259199715, -259226467, -259253181, -259279856, -259306494, -259333093,
    -259359654, -259386177, -259412662, -259439109, -259465517, -259491888, -259518220, -259544514,
    -259570770, -259596988, -259623167, -259649309, -259675412, -259701477, -259727504, -259753492,
    -259779443, -259805355, -259831229, -259857065, -259882862, -259908621, -259934342, -259960025,
    -259985670, -260011276, -260036845, -260062375, -260087866, -260113320, -260138735, -260164112,
    -260189450, -260214751, -260240013, -260265237, -260290422, -260315570, -260340679, -260365749,
    -260390782, -260415776, -260440732, -260465649, -260490529, -260515369, -260540172, -260564936,
    -260589662, -260614350, -260638999, -260663610, -260688183, -260712717, -260737213, -260761671,
    -260786090, -260810471, -260834813, -260859118, -260883383, -260907611, -260931800, -260955951,
    -260980063, -261004137, -261028173, -261052170, -261076129, -261100049, -261123931, -261147775,
    -261171580, -261195347, -261219075, -261242765, -261266416, -261290029, -261313604, -261337140,
    -261360638, -261384098, -261407518, -261430901, -261454245, -261477551, -261500818, -261524046,
    -261547237, -261570388, -261593502, -261616576, -261639613, -261662610, -261685570, -261708491,
    -261731373, -261754217, -261777022, -261799789, -261822518, -261845208, -261867859, -261890472,
    -261913046, -261935582, -261958079, -261980538, -262002958, -262025340, -262047683, -262069988,
    -262092254, -262114482, -262136671, -262158821, -262180933, -262203006, -262225041, -262247037,
    -262268995, -262290914, -262312795, -262334637, -262356440, -262378205, -262399931, -262421618,
    -262443267, -262464878, -262486450, -262507983, -262529477, -262550933, -262572351, -262593729,
    -262615070, -262636371, -262657634, -262678858, -262700044, -262721191, -262742299, -262763369,
    -262784400, -262805392, -262826346, -262847261, -262868138, -262888975, -262909774, -262930535,
    -262951257, -262971940, -262992584, -263013190, -263033757, -263054286, -263074775, -263095226,
    -263115639, -263136012, -263156347, -263176643, -263196901, -263217120, -263237300, -263257441,
    -263277544, -263297608, -263317633, -263337620, -263357567, -263377477, -263397347, -263417178,
    -263436971, -263456725, -263476441, -263496117, -263515755, -263535354, -263554915, -263574436,
    -263593919, -263613363, -263632768, -263652135, -263671463, -263690751, -263710002, -263729213,
    -263748386, -263767519, -263786614, -263805671, -263824688, -263843667, -263862607, -263881508,
    -263900370, -263919193, -263937978, -263956724, -263975431, -263994099, -264012728, -264031318,
    -264049870, -264068383, -264086857, -264105292, -264123688, -264142046, -264160364, -264178644,
    -264196885, -264215087, -264233250, -264251375, -264269460, -264287507, -264305514, -264323483,
    -264341413, -264359304, -264377156, -264394970, -264412744, -264430480, -264448177, -264465834,
    -264483453, -264501033, -264518574, -264536077, -264553540, -264570964, -264588350, -264605696,
    -264623004, -264640273, -264657502, -264674693, -264691845, -264708958, -264726032, -264743068,
    -264760064, -264777021, -264793939, -264810819, -264827659, -264844461, -264861223, -264877947,
    -264894632, -264911277, -264927884, -264944452, -264960981, -264977471, -264993922, -265010333,
    -265026706, -265043040, -265059335, -265075591, -265091808, -265107986, -265124125, -265140225,
    -265156286, -265172309, -265188292, -265204236, -265220141, -265236007, -265251834, -265267622,
    -265283371, -265299081, -265314752, -265330384, -265345977, -265361531, -265377046, -265392521,
    -265407958, -265423356, -265438715, -265454035, -265469315, -265484557, -265499759, -265514923,
    -265530048, -265545133, -265560179, -265575187, -265590155, -265605084, -265619974, -265634825,
    -265649638, -265664410, -265679144, -265693839, -265708495, -265723112, -265737689, -265752228,
    -265766727, -265781187, -265795609, -265809991, -265824334, -265838638, -265852903, -265867129,
    -265881315, -265895463, -265909571, -265923641, -265937671, -265951662, -265965614, -265979527,
    -265993401, -266007235, -266021031, -266034787, -266048505, -266062183, -266075822, -266089422,
    -266102983, -266116504, -266129987, -266143430, -266156834, -266170200, -266183526, -266196812,
    -266210060, -266223268, -266236438, -266249568, -266262659, -266275711, -266288724, -266301697,
    -266314632, -266327527, -266340383, -266353200, -266365977, -266378716, -266391415, -266404075,
    -266416696, -266429278, -266441821, -266454324, -266466789, -266479214, -266491600, -266503946,
    -266516254, -266528522, -266540751, -266552941, -266565092, -266577203, -266589276, -266601309,
    -266613302, -266625257, -266637173, -266649049, -266660886, -266672684, -266684442, -266696162,
    -266707842, -266719483, -266731084, -266742647, -266754170, -266765654, -266777099, -266788504,
    -266799871, -266811198, -266822486, -266833734, -266844944, -266856114, -266867244, -266878336,
    -266889388, -266900402, -266911375, -266922310, -266933205, -266944061, -266954878, -266965656,
    -266976394, -266987093, -266997753, -267008373, -267018955, -267029497, -267039999, -267050463,
    -267060887, -267071272, -267081617, -267091924, -267102191, -267112418, -267122607, -267132756,
    -267142866, -267152937, -267162968, -267172960, -267182913, -267192826, -267202700, -267212535,
    -267222331, -267232087, -267241804, -267251481, -267261120, -267270719, -267280278, -267289799,
    -267299280, -267308722, -267318124, -267327487, -267336811, -267346096, -267355341, -267364547,
    -267373713, -267382841, -267391929, -267400977, -267409987, -267418956, -267427887, -267436778,
    -267445630, -267454443, -267463216, -267471950, -267480645, -267489300, -267497916, -267506493,
    -267515030, -267523528, -267531986, -267540406, -267548786, -267557126, -267565427, -267573689,
    -267581912, -267590095, -267598238, -267606343, -267614408, -267622434, -267630420, -267638367,
    -267646275, -267654143, -267661972, -267669761, -267677512, -267685222, -267692894, -267700526,
    -267708119, -267715672, -267723186, -267730660, -267738096, -267745491, -267752848, -267760165,
    -267767443, -267774681, -267781880, -267789039, -267796160, -267803240, -267810282, -267817284,
    -267824246, -267831170, -267838053, -267844898, -267851703, -267858469, -267865195, -267871882,
    -267878529, -267885137, -267891706, -267898235, -267904725, -267911176, -267917587, -267923958,
    -267930291, -267936584, -267942837, -267949051, -267955226, -267961361, -267967457, -267973513,
    -267979530, -267985508, -267991446, -267997345, -268003204, -268009024, -268014805, -268020546,
    -268026248, -268031910, -268037533, -268043116, -268048660, -268054165, -268059630, -268065056,
    -268070442, -268075789, -268081097, -268086365, -268091593, -268096783, -268101932, -268107043,
    -268112114, -268117145, -268122137, -268127090, -268132003, -268136877, -268141711, -268146506,
    -268151262, -268155978, -268160654, -268165291, -268169889, -268174447, -268178966, -268183445,
    -268187885, -268192286, -268196647, -268200969, -268205251, -268209494, -268213697, -268217861,
    -268221985, -268226070, -268230115, -268234122, -268238088, -268242015, -268245903, -268249751,
    -268253560, -268257329, -268261059, -268264750, -268268401, -268272012, -268275584, -268279117,
    -268282610, -268286064, -268289478, -268292853, -268296188, -268299484, -268302740, -268305957,
    -268309135, -268312273, -268315372, -268318431, -268321450, -268324431, -268327371, -268330273,
    -268333134, -268335957, -268338740, -268341483, -268344187, -268346852, -268349477, -268352062,
    -268354608, -268357115, -268359582, -268362010, -268364398, -268366747, -268369056, -268371326,
    -268373556, -268375747, -268377899, -268380010, -268382083, -268384116, -268386109, -268388064,
    -268389978, -268391853, -268393689, -268395485, -268397242, -268398959, -268400637, -268402275,
    -268403874, -268405433, -268406953, -268408433, -268409874, -268411276, -268412638, -268413960,
    -268415243, -268416487, -268417691, -268418855, -268419981, -268421066, -268422112, -268423119,
    -268424086, -268425014, -268425902, -268426751, -268427560, -268428330, -268429061, -268429751,
    -268430403, -268431015, -268431587, -268432120, -268432614, -268433068, -268433482, -268433857,
    -268434193, -268434489, -268434745, -268434963, -268435140, -268435278, -268435377, -268435436,
    -268435456, -268435436, -268435377, -268435278, -268435140, -268434963, -268434745, -268434489,
    -268434193, -268433857, -268433482, -268433068, -268432614, -268432120, -268431587, -268431015,
    -268430403, -268429751, -268429061, -268428330, -268427560, -268426751, -268425902, -268425014,
    -268424086, -268423119, -268422112, -268421066, -268419981, -268418855, -268417691, -268416487,
    -268415243, -268413960, -268412638, -268411276, -268409874, -268408433, -268406953, -268405433,
    -268403874, -268402275, -268400637, -268398959, -268397242, -268395485, -268393689, -268391853,
    -268389978, -268388064, -268386109, -268384116, -268382083, -268380010, -268377899, -268375747,
    -268373556, -268371326, -268369056, -268366747, -268364398, -268362010, -268359582, -268357115,
    -268354608, -268352062, -268349477, -268346852, -268344187, -268341483, -268338740, -268335957,
    -268333134, -268330273, -268327371, -268324431, -268321450, -268318431, -268315372, -268312273,
    -268309135, -268305957, -268302740, -268299484, -268296188, -268292853, -268289478, -268286064,
    -268282610, -268279117, -268275584, -268272012, -268268401, -268264750, -268261059, -268257329,
    -268253560, -268249751, -268245903, -268242015, -268238088, -268234122, -268230115, -268226070,
    -268221985, -268217861, -268213697, -268209494, -268205251, -268200969, -268196647, -268192286,
    -268187885, -268183445, -268178966, -268174447, -268169889, -268165291, -268160654, -268155978,
    -268151262, -268146506, -268141711, -268136877, -268132003, -268127090, -268122137, -268117145,
    -268112114, -268107043, -268101932, -268096783, -268091593, -268086365, -268081097, -268075789,
    -268070442, -268065056, -268059630, -268054165, -268048660, -268043116, -268037533, -268031910,
    -268026248, -268020546, -268014805, -268009024, -268003204, -267997345, -267991446, -267985508,
    -267979530, -267973513, -267967457, -267961361, -267955226, -267949051, -267942837, -267936584,
    -267930291, -267923958, -267917587, -267911176, -267904725, -267898235, -267891706, -267885137,
    -267878529, -267871882, -267865195, -267858469, -267851703, -267844898, -267838053, -267831170,
    -267824246, -267817284, -267810282, -267803240, -267796160, -267789039, -267781880, -267774681,
    -267767443, -267760165, -267752848, -267745491, -267738096, -267730660, -267723186, -267715672,
    -267708119, -267700526, -267692894, -267685222, -267677512, -267669761, -267661972, -267654143,
    -267646275, -267638367, -267630420, -267622434, -267614408, -267606343, -267598238, -267590095,
    -267581912, -267573689, -267565427, -267557126, -267548786, -267540406, -267531986, -267523528,
    -267515030, -267506493, -267497916, -267489300, -267480645, -267471950, -267463216, -267454443,
    -267445630, -267436778, -267427887, -267418956, -267409987, -267400977, -267391929, -267382841,
    -267373713, -267364547, -267355341, -267346096, -267336811, -267327487, -267318124, -267308722,
    -267299280, -267289799, -267280278, -267270719, -267261120, -267251481, -267241804, -267232087,
    -267222331, -267212535, -267202700, -267192826, -267182913, -267172960, -267162968, -267152937,
    -267142866, -267132756, -267122607, -267112418, -267102191, -267091924, -267081617, -267071272,
    -267060887, -267050463, -267039999, -267029497, -267018955, -267008373, -266997753, -266987093,
    -266976394, -266965656, -266954878, -266944061, -266933205, -266922310, -266911375, -266900402,
    -266889388, -266878336, -266867244, -266856114, -266844944, -266833734, -266822486, -266811198,
    -266799871, -266788504, -266777099, -266765654, -266754170, -266742647, -266731084, -266719483,
    -266707842, -266696162, -266684442, -266672684, -266660886, -266649049, -266637173, -266625257,
    -266613302, -266601309, -266589276, -266577203, -266565092, -266552941, -266540751, -266528522,
    -266516254, -266503946, -266491600, -266479214, -266466789, -266454324, -266441821, -266429278,
    -266416696, -266404075, -266391415, -266378716, -266365977, -266353200, -266340383, -266327527,
    -266314632, -266301697, -266288724, -266275711, -266262659, -266249568, -266236438, -266223268,
    -266210060, -266196812, -266183526, -266170200, -266156834, -266143430, -266129987, -266116504,
    -266102983, -266089422, -266075822, -266062183, -266048505, -266034787, -266021031, -266007235,
    -265993401, -265979527, -265965614, -265951662, -265937671, -265923641, -265909571, -265895463,
    -265881315, -265867129, -265852903, -265838638, -265824334, -265809991, -265795609, -265781187,
    -265766727, -265752228, -265737689, -265723112, -265708495, -265693839, -265679144, -265664410,
    -265649638, -265634825, -265619974, -265605084, -265590155, -265575187, -265560179, -265545133,
    -265530048, -265514923, -265499759, -265484557, -265469315, -265454035, -265438715, -265423356,
    -265407958, -265392521, -265377046, -265361531, -265345977, -265330384, -265314752, -265299081,
    -265283371, -265267622, -265251834, -265236007, -265220141, -265204236, -265188292, -265172309,
    -265156286, -265140225, -265124125, -265107986, -265091808, -265075591, -265059335, -265043040,
    -265026706, -265010333, -264993922, -264977471, -264960981, -264944452, -264927884, -264911277,
    -264894632, -264877947, -264861223, -264844461, -264827659, -264810819, -264793939, -264777021,
    -264760064, -264743068, -264726032, -264708958, -264691845, -264674693, -264657502, -264640273,
    -264623004, -264605696, -264588350, -264570964, -264553540, -264536077, -264518574, -264501033,
    -264483453, -264465834, -264448177, -264430480, -264412744, -264394970, -264377156, -264359304,
    -264341413, -264323483, -264305514, -264287507, -264269460, -264251375, -264233250, -264215087,
    -264196885, -264178644, -264160364, -264142046, -264123688, -264105292, -264086857, -264068383,
    -264049870, -264031318, -264012728, -263994099, -263975431, -263956724, -263937978, -263919193,
    -263900370, -263881508, -263862607, -263843667, -263824688, -263805671, -263786614, -263767519,
    -263748386, -263729213, -263710002, -263690751, -263671463, -263652135, -263632768, -263613363,
    -263593919, -263574436, -263554915, -263535354, -263515755, -263496117, -263476441, -263456725,
    -263436971, -263417178, -263397347, -263377477, -263357567, -263337620, -263317633, -263297608,
    -263277544, -263257441, -263237300, -263217120, -263196901, -263176643, -263156347, -263136012,
    -263115639, -263095226, -263074775, -263054286, -263033757, -263013190, -262992584, -262971940,
    -262951257, -262930535, -262909774, -262888975, -262868138, -262847261, -262826346, -262805392,
    -262784400, -262763369, -262742299, -262721191, -262700044, -262678858, -262657634, -262636371,
    -262615070, -262593729, -262572351, -262550933, -262529477, -262507983, -262486450, -262464878,
    -262443267, -262421618, -262399931, -262378205, -262356440, -262334637, -262312795, -262290914,
    -262268995, -262247037, -262225041, -262203006, -262180933, -262158821, -262136671, -262114482,
    -262092254, -262069988, -262047683, -262025340, -262002958, -261980538, -261958079, -261935582,
    -261913046, -261890472, -261867859, -261845208, -261822518, -261799789, -261777022, -261754217,
    -261731373, -261708491, -261685570, -261662610, -261639613, -261616576, -261593502, -261570388,
    -261547237, -261524046, -261500818, -261477551, -261454245, -261430901, -261407518, -261384098,
    -261360638, -261337140, -261313604, -261290029, -261266416, -261242765, -261219075, -261195347,
    -261171580, -261147775, -261123931, -261100049, -261076129, -261052170, -261028173, -261004137,
    -260980063, -260955951, -260931800, -260907611, -260883383, -260859118, -260834813, -260810471,
    -260786090, -260761671, -260737213, -260712717, -260688183, -260663610, -260638999, -260614350,
    -260589662, -260564936, -260540172, -260515369, -260490529, -260465649, -260440732, -260415776,
    -260390782, -260365749, -260340679, -260315570, -260290422, -260265237, -260240013, -260214751,
    -260189450, -260164112, -260138735, -260113320, -260087866, -260062375, -260036845, -260011276,
    -259985670, -259960025, -259934342, -259908621, -259882862, -259857065, -259831229, -259805355,
    -259779443, -259753492, -259727504, -259701477, -259675412, -259649309, -259623167, -259596988,
    -259570770, -259544514, -259518220, -259491888, -259465517, -259439109, -259412662, -259386177,
    -259359654, -259333093, -259306494, -259279856, -259253181, -259226467, -259199715, -259172925,
    -259146097, -259119231, -259092327, -259065384, -259038404, -259011385, -258984329, -258957234,
    -258930101, -258902930, -258875721, -258848474, -258821189, -258793866, -258766504, -258739105,
    -258711668, -258684192, -258656679, -258629127, -258601538, -258573910, -258546245, -258518541,
    -258490799, -258463020, -258435202, -258407346, -258379453, -258351521, -258323551, -258295544,
    -258267498, -258239414, -258211293, -258183133, -258154935, -258126700, -258098426, -258070115,
    -258041766, -258013378, -257984953, -257956490, -257927988, -257899449, -257870872, -257842257,
    -257813604, -257784914, -257756185, -257727418, -257698614, -257669771, -257640891, -257611973,
    -257583017, -257554023, -257524991, -257495921, -257466813, -257437668, -257408485, -257379263,
    -257350004, -257320708, -257291373, -257262000, -257232590, -257203142, -257173656, -257144132,
    -257114570, -257084970, -257055333, -257025658, -256995945, -256966194, -256936406, -256906579,
    -256876715, -256846814, -256816874, -256786896, -256756881, -256726828, -256696738, -256666609,
    -256636443, -256606239, -256575997, -256545718, -256515401, -256485046, -256454653, -256424223,
    -256393755, -256363249, -256332706, -256302125, -256271506, -256240849, -256210155, -256179423,
    -256148654, -256117847, -256087002, -256056119, -256025199, -255994241, -255963246, -255932212,
    -255901142, -255870033, -255838887, -255807703, -255776482, -255745223, -255713927, -255682593,
    -255651221, -255619811, -255588365, -255556880, -255525358, -255493798, -255462201, -255430566,
    -255398894, -255367184, -255335436, -255303651, -255271829, -255239968, -255208071, -255176135,
    -255144163, -255112152, -255080105, -255048019, -255015896, -254983736, -254951538, -254919303,
    -254887030, -254854720, -254822372, -254789987, -254757564, -254725104, -254692606, -254660071,
    -254627499, -254594888, -254562241, -254529556, -254496834, -254464074, -254431277, -254398442,
    -254365570, -254332661, -254299714, -254266730, -254233708, -254200649, -254167553, -254134419,
    -254101248, -254068039, -254034793, -254001510, -253968189, -253934832, -253901436, -253868004,
    -253834534, -253801026, -253767482, -253733900, -253700280, -253666624, -253632930, -253599199,
    -253565430, -253531624, -253497781, -253463901, -253429983, -253396028, -253362036, -253328007,
    -253293940, -253259836, -253225695, -253191517, -253157301, -253123048, -253088758, -253054431,
    -253020066, -252985664, -252951225, -252916749, -252882236, -252847685, -252813098, -252778473,
    -252743810, -252709111, -252674375, -252639601, -252604790, -252569943, -252535057, -252500135,
    -252465176, -252430179, -252395146, -252360075, -252324967, -252289822, -252254640, -252219421,
    -252184165, -252148872, -252113541, -252078174, -252042769, -252007328, -251971849, -251936333,
    -251900781, -251865191, -251829564, -251793900, -251758199, -251722461, -251686686, -251650874,
    -251615025, -251579139, -251543216, -251507256, -251471259, -251435225, -251399154, -251363046,
    -251326901, -251290719, -251254501, -251218245, -251181952, -251145622, -251109256, -251072852,
    -251036412, -250999935, -250963420, -250926869, -250890281, -250853656, -250816994, -250780295,
    -250743560, -250706787, -250669978, -250633132, -250596248, -250559328, -250522372, -250485378,
    -250448347, -250411280, -250374176, -250337035, -250299857, -250262642, -250225391, -250188103,
    -250150778, -250113416, -250076017, -250038582, -250001110, -249963601, -249926055, -249888473,
    -249850854, -249813198, -249775505, -249737776, -249700009, -249662207, -249624367, -249586491,
    -249548578, -249510628, -249472642, -249434619, -249396559, -249358462, -249320329, -249282160,
    -249243953, -249205710, -249167430, -249129114, -249090761, -249052371, -249013945, -248975482,
    -248936982, -248898446, -248859874, -248821264, -248782618, -248743936, -248705217, -248666461,
    -248627669, -248588840, -248549974, -248511073, -248472134, -248433159, -248394147, -248355099,
    -248316015, -248276894, -248237736, -248198542, -248159311, -248120044, -248080740, -248041400,
    -248002024, -247962611, -247923161, -247883675, -247844152, -247804594, -247764998, -247725366,
    -247685698, -247645993, -247606252, -247566475, -247526661, -247486811, -247446924, -247407001,
    -247367041, -247327045, -247287013, -247246945, -247206840, -247166698, -247126521, -247086307,
    -247046056, -247005770, -246965447, -246925087, -246884692, -246844260, -246803791, -246763287,
    -246722746, -246682169, -246641555, -246600906, -246560220, -246519497, -246478739, -246437944,
    -246397113, -246356246, -246315343, -246274403, -246233427, -246192415, -246151367, -246110282,
    -246069161, -246028005, -245986811, -245945582, -245904317, -245863015, -245821677, -245780304,
    -245738894, -245697447, -245655965, -245614447, -245572892, -245531301, -245489675, -245448012,
    -245406313, -245364578, -245322806, -245280999, -245239156, -245197276, -245155361, -245113409,
    -245071422, -245029398, -244987339, -244945243, -244903111, -244860944, -244818740, -244776500,
    -244734224, -244691913, -244649565, -244607181, -244564762, -244522306, -244479814, -244437287,
    -244394723, -244352124, -244309489, -244266817, -244224110, -244181367, -244138588, -244095773,
    -244052922, -244010035, -243967113, -243924154, -243881160, -243838130, -243795063, -243751961,
    -243708824, -243665650, -243622441, -243579195, -243535914, -243492597, -243449244, -243405856,
    -243362431, -243318971, -243275475, -243231944, -243188376, -243144773, -243101134, -243057459,
    -243013748, -242970002, -242926220, -242882402, -242838549, -242794660, -242750735, -242706774,
    -242662778, -242618746, -242574679, -242530575, -242486436, -242442262, -242398051, -242353805,
    -242309524, -242265207, -242220854, -242176465, -242132041, -242087581, -242043086, -241998555,
    -241953989, -241909387, -241864749, -241820076, -241775367, -241730623, -241685843, -241641027,
    -241596176, -241551290, -241506368, -241461410, -241416417, -241371389, -241326325, -241281225,
    -241236090, -241190919, -241145713, -241100472, -241055195, -241009883, -240964535, -240919152,
    -240873733, -240828279, -240782789, -240737264, -240691704, -240646108, -240600477, -240554811,
    -240509109, -240463372, -240417599, -240371791, -240325948, -240280069, -240234155, -240188206,
    -240142221, -240096201, -240050146, -240004055, -239957929, -239911768, -239865571, -239819340,
    -239773073, -239726770, -239680433, -239634060, -239587652, -239541209, -239494730, -239448216,
    -239401668, -239355083, -239308464, -239261809, -239215120, -239168395, -239121635, -239074839,
    -239028009, -238981144, -238934243, -238887307, -238840336, -238793330, -238746289, -238699212,
    -238652101, -238604954, -238557773, -238510556, -238463304, -238416017, -238368695, -238321338,
    -238273946, -238226519, -238179057, -238131560, -238084028, -238036461, -237988858, -237941221,
    -237893549, -237845842, -237798100, -237750323, -237702510, -237654663, -237606781, -237558864,
    -237510913, -237462926, -237414904, -237366847, -237318756, -237270629, -237222468, -237174272,
    -237126041, -237077775, -237029474, -236981138, -236932767, -236884362, -236835922, -236787447,
    -236738937, -236690392, -236641812, -236593198, -236544549, -236495865, -236447146, -236398393,
    -236349605, -236300782, -236251924, -236203031, -236154104, -236105142, -236056145, -236007114,
    -235958048, -235908947, -235859811, -235810641, -235761436, -235712197, -235662923, -235613614,
    -235564270, -235514892, -235465479, -235416032, -235366550, -235317033, -235267482, -235217896,
    -235168275, -235118620, -235068930, -235019206, -234969447, -234919654, -234869826, -234819964,
    -234770067, -234720135, -234670169, -234620169, -234570134, -234520064, -234469960, -234419822,
    -234369649, -234319441, -234269199, -234218923, -234168612, -234118267, -234067887, -234017473,
    -233967025, -233916542, -233866024, -233815473, -233764886, -233714266, -233663611, -233612922,
    -233562198, -233511440, -233460648, -233409821, -233358960, -233308065, -233257136, -233206172,
    -233155174, -233104141, -233053074, -233001973, -232950838, -232899668, -232848465, -232797227,
    -232745954, -232694648, -232643307, -232591932, -232540523, -232489080, -232437602, -232386090,
    -232334544, -232282964, -232231350, -232179702, -232128019, -232076302, -232024552, -231972767,
    -231920948, -231869094, -231817207, -231765286, -231713330, -231661341, -231609317, -231557260,
    -231505168, -231453042, -231400882, -231348689, -231296461, -231244199, -231191903, -231139573,
    -231087209, -231034811, -230982380, -230929914, -230877414, -230824880, -230772313, -230719711,
    -230667075, -230614406, -230561703, -230508965, -230456194, -230403389, -230350550, -230297677,
    -230244771, -230191830, -230138856, -230085847, -230032805, -229979729, -229926619, -229873476,
    -229820298, -229767087, -229713842, -229660564, -229607251, -229553905, -229500525, -229447111,
    -229393663, -229340182, -229286667, -229233118, -229179536, -229125920, -229072270, -229018586,
    -228964869, -228911118, -228857333, -228803515, -228749663, -228695778, -228641859, -228587906,
    -228533919, -228479899, -228425846, -228371759, -228317638, -228263483, -228209296, -228155074,
    -228100819, -228046530, -227992208, -227937853, -227883463, -227829041, -227774584, -227720095,
    -227665572, -227611015, -227556425, -227501801, -227447144, -227392453, -227337729, -227282972,
    -227228181, -227173357, -227118499, -227063608, -227008684, -226953726, -226898735, -226843710,
    -226788652, -226733561, -226678436, -226623278, -226568087, -226512862, -226457604, -226402313,
    -226346988, -226291630, -226236239, -226180815, -226125357, -226069866, -226014342, -225958785,
    -225903194, -225847570, -225791913, -225736223, -225680499, -225624743, -225568953, -225513130,
    -225457274, -225401384, -225345462, -225289506, -225233517, -225177495, -225121440, -225065352,
    -225009231, -224953077, -224896889, -224840669, -224784415, -224728129, -224671809, -224615456,
    -224559071, -224502652, -224446200, -224389715, -224333198, -224276647, -224220063, -224163446,
    -224106797, -224050114, -223993398, -223936650, -223879868, -223823054, -223766206, -223709326,
    -223652413, -223595467, -223538488, -223481476, -223424432, -223367354, -223310244, -223253101,
    -223195925, -223138716, -223081474, -223024199, -222966892, -222909552, -222852179, -222794774,
    -222737335, -222679864, -222622360, -222564823, -222507254, -222449652, -222392017, -222334350,
    -222276649, -222218916, -222161151, -222103353, -222045522, -221987658, -221929762, -221871833,
    -221813871, -221755877, -221697850, -221639791, -221581699, -221523575, -221465417, -221407228,
    -221349006, -221290751, -221232463, -221174143, -221115791, -221057406, -220998989, -220940539,
    -220882056, -220823541, -220764994, -220706414, -220647802, -220589157, -220530480, -220471770,
    -220413028, -220354254, -220295447, -220236607, -220177736, -220118832, -220059895, -220000926,
    -219941925, -219882892, -219823826, -219764728, -219705597, -219646434, -219587239, -219528012,
    -219468752, -219409460, -219350136, -219290779, -219231391, -219171970, -219112516, -219053031,
    -218993513, -218933964, -218874381, -218814767, -218755121, -218695442, -218635731, -218575988,
    -218516213, -218456406, -218396567, -218336695, -218276792, -218216856, -218156888, -218096889,
    -218036857, -217976793, -217916697, -217856568, -217796408, -217736216, -217675992, -217615736,
    -217555448, -217495127, -217434775, -217374391, -217313975, -217253527, -217193047, -217132535,
    -217071991, -217011415, -216950807, -216890168, -216829496, -216768793, -216708057, -216647290,
    -216586491, -216525660, -216464797, -216403903, -216342976, -216282018, -216221028, -216160006,
    -216098952, -216037867, -215976750, -215915601, -215854420, -215793208, -215731964, -215670688,
    -215609380, -215548041, -215486670, -215425267, -215363832, -215302366, -215240869, -215179339,
    -215117778, -215056185, -214994561, -214932905, -214871218, -214809498, -214747748, -214685965,
    -214624151, -214562306, -214500429, -214438520, -214376580, -214314609, -214252605, -214190571,
    -214128505, -214066407, -214004278, -213942117, -213879925, -213817702, -213755447, -213693160,
    -213630842, -213568493, -213506112, -213443700, -213381257, -213318782, -213256276, -213193738,
    -213131169, -213068569, -213005937, -212943275, -212880580, -212817855, -212755098, -212692310,
    -212629490, -212566640, -212503758, -212440844, -212377900, -212314924, -212251917, -212188879,
    -212125810, -212062709, -211999578, -211936415, -211873221, -211809995, -211746739, -211683451,
    -211620133, -211556783, -211493402, -211429990, -211366547, -211303073, -211239568, -211176031,
    -211112464, -211048865, -210985236, -210921575, -210857884, -210794161, -210730408, -210666623,
    -210602808, -210538961, -210475084, -210411176, -210347236, -210283266, -210219265, -210155233,
    -210091170, -210027076, -209962951, -209898795, -209834609, -209770391, -209706143, -209641864,
    -209577554, -209513213, -209448842, -209384439, -209320006, -209255542, -209191047, -209126522,
    -209061966, -208997379, -208932761, -208868112, -208803433, -208738723, -208673983, -208609212,
    -208544410, -208479577, -208414714, -208349820, -208284895, -208219940, -208154954, -208089938,
    -208024891, -207959813, -207894705, -207829566, -207764396, -207699197, -207633966, -207568705,
    -207503414, -207438091, -207372739, -207307356, -207241942, -207176498, -207111024, -207045519,
    -206979983, -206914418, -206848821, -206783195, -206717538, -206651850, -206586132, -206520384,
    -206454605, -206388796, -206322957, -206257087, -206191187, -206125257, -206059296, -205993305,
    -205927284, -205861232, -205795150, -205729038, -205662896, -205596723, -205530520, -205464287,
    -205398024, -205331730, -205265407, -205199053, -205132669, -205066254, -204999810, -204933335,
    -204866831, -204800296, -204733731, -204667136, -204600511, -204533856, -204467170, -204400455,
    -204333709, -204266934, -204200128, -204133293, -204066427, -203999532, -203932606, -203865650,
    -203798665, -203731649, -203664604, -203597528, -203530423, -203463288, -203396122, -203328927,
    -203261702, -203194447, -203127162, -203059847, -202992503, -202925128, -202857724, -202790290,
    -202722826, -202655332, -202587809, -202520255, -202452672, -202385059, -202317416, -202249744,
    -202182042, -202114310, -202046548, -201978757, -201910936, -201843085, -201775205, -201707295,
    -201639355, -201571385, -201503386, -201435357, -201367299, -201299211, -201231094, -201162946,
    -201094770, -201026563, -200958327, -200890062, -200821767, -200753443, -200685088, -200616705,
    -200548292, -200479849, -200411377, -200342876, -200274345, -200205784, -200137194, -200068575,
    -199999926, -199931248, -199862541, -199793804, -199725037, -199656242, -199587417, -199518562,
    -199449678, -199380765, -199311823, -199242851, -199173850, -199104820, -199035760, -198966671,
    -198897553, -198828406, -198759229, -198690023, -198620788, -198551524, -198482230, -198412908,
    -198343556, -198274175, -198204765, -198135325, -198065857, -197996359, -197926832, -197857277,
    -197787692, -197718078, -197648435, -197578762, -197509061, -197439331, -197369571, -197299783,
    -197229966, -197160119, -197090244, -197020340, -196950406, -196880444, -196810453, -196740433,
    -196670384, -196600305, -196530198, -196460063, -196389898, -196319704, -196249482, -196179230,
    -196108950, -196038641, -195968303, -195897936, -195827541, -195757117, -195686663, -195616182,
    -195545671, -195475131, -195404563, -195333966, -195263341, -195192686, -195122003, -195051291,
    -194980551, -194909782, -194838984, -194768158, -194697303, -194626419, -194555506, -194484566,
    -194413596, -194342598, -194271571, -194200516, -194129432, -194058319, -193987179, -193916009,
    -193844811, -193773585, -193702329, -193631046, -193559734, -193488394, -193417025, -193345627,
    -193274202, -193202747, -193131265, -193059754, -192988214, -192916646, -192845050, -192773426,
    -192701773, -192630092, -192558382, -192486644, -192414878, -192343084, -192271261, -192199410,
    -192127530, -192055623, -191983687, -191911723, -191839731, -191767710, -191695662, -191623585,
    -191551480, -191479346, -191407185, -191334995, -191262778, -191190532, -191118258, -191045956,
    -190973626, -190901268, -190828881, -190756467, -190684025, -190611554, -190539056, -190466529,
    -190393975, -190321392, -190248782, -190176143, -190103477, -190030782, -189958060, -189885309,
    -189812531, -189739725, -189666891, -189594029, -189521139, -189448222, -189375276, -189302303,
    -189229301, -189156272, -189083215, -189010131, -188937018, -188863878, -188790710, -188717514,
    -188644290, -188571039, -188497760, -188424453, -188351119, -188277756, -188204366, -188130949,
    -188057504, -187984031, -187910530, -187837002, -187763446, -187689863, -187616252, -187542613,
    -187468947, -187395253, -187321532, -187247783, -187174007, -187100203, -187026371, -186952512,
    -186878626, -186804712, -186730770, -186656802, -186582805, -186508781, -186434730, -186360652,
    -186286546, -186212412, -186138251, -186064063, -185989848, -185915605, -185841334, -185767037,
    -185692712, -185618360, -185543980, -185469573, -185395139, -185320678, -185246189, -185171674,
    -185097131, -185022560, -184947963, -184873338, -184798686, -184724007, -184649301, -184574567,
    -184499807, -184425019, -184350204, -184275363, -184200494, -184125597, -184050674, -183975724,
    -183900747, -183825742, -183750711, -183675653, -183600567, -183525455, -183450315, -183375149,
    -183299956, -183224735, -183149488, -183074214, -182998913, -182923585, -182848230, -182772848,
    -182697439, -182622004, -182546541, -182471052, -182395536, -182319993, -182244423, -182168827,
    -182093203, -182017553, -181941876, -181866172, -181790442, -181714685, -181638901, -181563090,
    -181487253, -181411389, -181335499, -181259581, -181183637, -181107667, -181031669, -180955645,
    -180879595, -180803518, -180727414, -180651284, -180575127, -180498944, -180422734, -180346497,
    -180270234, -180193945, -180117629, -180041286, -179964917, -179888522, -179812100, -179735652,
    -179659177, -179582676, -179506148, -179429594, -179353014, -179276407, -179199774, -179123114,
    -179046428, -178969716, -178892978, -178816213, -178739422, -178662604, -178585761, -178508891,
    -178431995, -178355072, -178278123, -178201149, -178124148, -178047120, -177970067, -177892987,
    -177815881, -177738749, -177661591, -177584407, -177507197, -177429960, -177352698, -177275409,
    -177198094, -177120754, -177043387, -176965994, -176888575, -176811130, -176733659, -176656163,
    -176578640, -176501091, -176423516, -176345915, -176268289, -176190636, -176112958, -176035253,
    -175957523, -175879767, -175801985, -175724177, -175646343, -175568484, -175490598, -175412687,
    -175334750, -175256787, -175178799, -175100784, -175022744, -174944678, -174866587, -174788470,
    -174710327, -174632158, -174553964, -174475744, -174397498, -174319227, -174240930, -174162607,
    -174084259, -174005885, -173927486, -173849061, -173770610, -173692134, -173613633, -173535105,
    -173456553, -173377975, -173299371, -173220742, -173142087, -173063407, -172984701, -172905970,
    -172827214, -172748432, -172669625, -172590792, -172511934, -172433051, -172354142, -172275208,
    -172196248, -172117263, -172038253, -171959218, -171880157, -171801071, -171721960, -171642824,
    -171563662, -171484475, -171405263, -171326025, -171246763, -171167475, -171088162, -171008824,
    -170929461, -170850072, -170770659, -170691220, -170611756, -170532267, -170452754, -170373215,
    -170293651, -170214061, -170134447, -170054808, -169975144, -169895455, -169815741, -169736002,
    -169656238, -169576449, -169496635, -169416796, -169336932, -169257043, -169177130, -169097191,
    -169017228, -168937240, -168857227, -168777189, -168697126, -168617038, -168536926, -168456789,
    -168376627, -168296440, -168216229, -168135993, -168055732, -167975447, -167895136, -167814801,
    -167734442, -167654057, -167573648, -167493215, -167412756, -167332274, -167251766, -167171234,
    -167090677, -167010096, -166929490, -166848860, -166768205, -166687526, -166606822, -166526093,
    -166445340, -166364563, -166283761, -166202935, -166122084, -166041209, -165960309, -165879385,
    -165798437, -165717464, -165636467, -165555445, -165474399, -165393329, -165312235, -165231116,
    -165149973, -165068805, -164987613, -164906397, -164825157, -164743893, -164662604, -164581291,
    -164499954, -164418593, -164337207, -164255797, -164174364, -164092906, -164011424, -163929917,
    -163848387, -163766833, -163685254, -163603651, -163522025, -163440374, -163358699, -163277001,
    -163195278, -163113531, -163031760, -162949965, -162868147, -162786304, -162704437, -162622547,
    -162540633, -162458694, -162376732, -162294746, -162212736, -162130702, -162048644, -161966563,
    -161884457, -161802328, -161720175, -161637999, -161555798, -161473574, -161391326, -161309054,
    -161226759, -161144439, -161062096, -160979730, -160897340, -160814926, -160732488, -160650027,
    -160567542, -160485034, -160402502, -160319946, -160237367, -160154764, -160072138, -159989488,
    -159906814, -159824118, -159741397, -159658653, -159575886, -159493095, -159410281, -159327443,
    -159244582, -159161697, -159078789, -158995858, -158912903, -158829925, -158746923, -158663898,
    -158580850, -158497778, -158414684, -158331565, -158248424, -158165259, -158082071, -157998860,
    -157915626, -157832368, -157749087, -157665783, -157582456, -157499105, -157415732, -157332335,
    -157248915, -157165472, -157082006, -156998517, -156915004, -156831469, -156747910, -156664329,
    -156580724, -156497097, -156413446, -156329772, -156246076, -156162356, -156078614, -155994848,
    -155911060, -155827248, -155743414, -155659557, -155575677, -155491774, -155407848, -155323899,
    -155239928, -155155933, -155071916, -154987876, -154903813, -154819728, -154735619, -154651488,
    -154567334, -154483158, -154398959, -154314737, -154230492, -154146224, -154061934, -153977622,
    -153893286, -153808928, -153724548, -153640145, -153555719, -153471270, -153386799, -153302306,
    -153217790, -153133251, -153048690, -152964106, -152879500, -152794872, -152710221, -152625547,
    -152540851, -152456133, -152371392, -152286629, -152201843, -152117035, -152032204, -151947352,
    -151862477, -151777579, -151692659, -151607717, -151522753, -151437766, -151352757, -151267726,
    -151182673, -151097597, -151012499, -150927379, -150842237, -150757072, -150671886, -150586677,
    -150501446, -150416193, -150330918, -150245620, -150160301, -150074959, -149989596, -149904210,
    -149818802, -149733373, -149647921, -149562447, -149476952, -149391434, -149305894, -149220332,
    -149134749, -149049143, -148963516, -148877867, -148792195, -148706502, -148620787, -148535050,
    -148449292, -148363511, -148277709, -148191884, -148106039, -148020171, -147934281, -147848370,
    -147762437, -147676482, -147590506, -147504508, -147418488, -147332446, -147246383, -147160298,
    -147074192, -146988063, -146901914, -146815742, -146729549, -146643335, -146557099, -146470841,
    -146384562, -146298261, -146211939, -146125595, -146039230, -145952843, -145866435, -145780005,
    -145693554, -145607082, -145520588, -145434073, -145347536, -145260978, -145174399, -145087798,
    -145001176, -144914532, -144827867, -144741181, -144654474, -144567745, -144480995, -144394224,
    -144307432, -144220618, -144133784, -144046928, -143960050, -143873152, -143786233, -143699292,
    -143612330, -143525347, -143438343, -143351318, -143264272, -143177205, -143090116, -143003007,
    -142915876, -142828725, -142741553, -142654359, -142567145, -142479909, -142392653, -142305376,
    -142218078, -142130758, -142043418, -141956058, -141868676, -141781273, -141693850, -141606405,
    -141518940, -141431454, -141343947, -141256420, -141168872, -141081302, -140993713, -140906102,
    -140818471, -140730819, -140643146, -140555453, -140467738, -140380004, -140292248, -140204472,
    -140116676, -140028859, -139941021, -139853162, -139765283, -139677384, -139589464, -139501523,
    -139413562, -139325580, -139237578, -139149556, -139061513, -138973449, -138885365, -138797261,
    -138709136, -138620991, -138532825, -138444639, -138356433, -138268206, -138179959, -138091692,
    -138003405, -137915097, -137826768, -137738420, -137650051, -137561662, -137473253, -137384824,
    -137296374, -137207904, -137119414, -137030904, -136942374, -136853823, -136765253, -136676662,
    -136588051, -136499420, -136410770, -136322098, -136233407, -136144696, -136055965, -135967214,
    -135878443, -135789652, -135700841, -135612010, -135523159, -135434288, -135345397, -135256486,
    -135167556, -135078605, -134989635, -134900645, -134811634, -134722605, -134633555, -134544485,
    -134455396, -134366287, -134277158, -134188010, -134098841, -134009653, -133920446, -133831218,
    -133741971, -133652704, -133563418, -133474112, -133384786, -133295441, -133206076, -133116691,
    -133027287, -132937863, -132848420, -132758957, -132669475, -132579973, -132490452, -132400911,
    -132311351, -132221771, -132132172, -132042554, -131952916, -131863258, -131773581, -131683885,
    -131594170, -131504435, -131414680, -131324907, -131235114, -131145302, -131055470, -130965620,
    -130875750, -130785860, -130695952, -130606024, -130516077, -130426111, -130336126, -130246121,
    -130156098, -130066055, -129975993, -129885912, -129795812, -129705693, -129615554, -129525397,
    -129435221, -129345025, -129254811, -129164577, -129074325, -128984054, -128893763, -128803454,
    -128713125, -128622778, -128532412, -128442027, -128351623, -128261200, -128170759, -128080298,
    -127989819, -127899321, -127808804, -127718268, -127627713, -127537140, -127446548, -127355937,
    -127265307, -127174659, -127083992, -126993306, -126902602, -126811879, -126721137, -126630377,
    -126539598, -126448800, -126357984, -126267150, -126176296, -126085424, -125994534, -125903625,
    -125812698, -125721752, -125630787, -125539804, -125448803, -125357783, -125266745, -125175688,
    -125084613, -124993520, -124902408, -124811278, -124720129, -124628962, -124537777, -124446573,
    -124355351, -124264111, -124172853, -124081576, -123990281, -123898968, -123807636, -123716287,
    -123624919, -123533533, -123442129, -123350706, -123259266, -123167807, -123076331, -122984836,
    -122893323, -122801792, -122710243, -122618676, -122527091, -122435488, -122343866, -122252227,
    -122160570, -122068895, -121977202, -121885491, -121793762, -121702015, -121610251, -121518468,
    -121426668, -121334849, -121243013, -121151159, -121059287, -120967398, -120875490, -120783565,
    -120691622, -120599662, -120507683, -120415687, -120323673, -120231642, -120139592, -120047525,
    -119955441, -119863339, -119771219, -119679081, -119586926, -119494754, -119402563, -119310356,
    -119218130, -119125888, -119033627, -118941349, -118849054, -118756741, -118664411, -118572063,
    -118479698, -118387315, -118294915, -118202498, -118110063, -118017611, -117925141, -117832654,
    -117740150, -117647628, -117555090, -117462533, -117369960, -117277369, -117184762, -117092136,
    -116999494, -116906834, -116814158, -116721464, -116628753, -116536024, -116443279, -116350516,
    -116257737, -116164940, -116072126, -115979295, -115886447, -115793582, -115700700, -115607801,
    -115514885, -115421952, -115329002, -115236035, -115143051, -115050050, -114957033, -114863998,
    -114770946, -114677878, -114584793, -114491691, -114398572, -114305436, -114212283, -114119114,
    -114025927, -113932724, -113839505, -113746268, -113653015, -113559745, -113466458, -113373155,
    -113279835, -113186498, -113093145, -112999775, -112906389, -112812986, -112719566, -112626129,
    -112532677, -112439207, -112345721, -112252219, -112158700, -112065164, -111971612, -111878044,
    -111784459, -111690858, -111597240, -111503606, -111409955, -111316288, -111222605, -111128905,
    -111035189, -110941457, -110847708, -110753943, -110660162, -110566364, -110472550, -110378720,
    -110284874, -110191011, -110097133, -110003238, -109909327, -109815400, -109721456, -109627497,
    -109533521, -109439529, -109345521, -109251497, -109157457, -109063401, -108969329, -108875241,
    -108781137, -108687017, -108592881, -108498729, -108404561, -108310377, -108216177, -108121961,
    -108027729, -107933481, -107839218, -107744939, -107650643, -107556332, -107462005, -107367663,
    -107273304, -107178930, -107084540, -106990134, -106895713, -106801276, -106706823, -106612354,
    -106517870, -106423370, -106328854, -106234323, -106139776, -106045214, -105950636, -105856042,
    -105761433, -105666808, -105572168, -105477512, -105382841, -105288154, -105193452, -105098734,
    -105004000, -104909252, -104814488, -104719708, -104624913, -104530103, -104435277, -104340436,
    -104245580, -104150708, -104055821, -103960919, -103866001, -103771068, -103676120, -103581156,
    -103486178, -103391184, -103296175, -103201150, -103106111, -103011056, -102915987, -102820902,
    -102725802, -102630687, -102535556, -102440411, -102345251, -102250075, -102154885, -102059679,
    -101964459, -101869223, -101773973, -101678707, -101583427, -101488132, -101392821, -101297496,
    -101202156, -101106801, -101011431, -100916047, -100820647, -100725233, -100629804, -100534360,
    -100438901, -100343427, -100247939, -100152436, -100056918, -99961386, -99865839, -99770277,
    -99674700, -99579109, -99483503, -99387883, -99292248, -99196598, -99100934, -99005255,
    -98909562, -98813854, -98718131, -98622394, -98526643, -98430877, -98335096, -98239301,
    -98143492, -98047668, -97951830, -97855977, -97760110, -97664229, -97568333, -97472423,
    -97376498, -97280560, -97184606, -97088639, -96992657, -96896661, -96800651, -96704627,
    -96608588, -96512535, -96416468, -96320387, -96224292, -96128182, -96032059, -95935921,
    -95839769, -95743603, -95647423, -95551229, -95455020, -95358798, -95262562, -95166312,
    -95070047, -94973769, -94877477, -94781171, -94684851, -94588517, -94492169, -94395807,
    -94299431, -94203042, -94106638, -94010221, -93913790, -93817345, -93720886, -93624414,
    -93527927, -93431427, -93334914, -93238386, -93141845, -93045290, -92948721, -92852139,
    -92755543, -92658934, -92562310, -92465674, -92369023, -92272359, -92175682, -92078991,
    -91982286, -91885568, -91788836, -91692091, -91595332, -91498560, -91401774, -91304975,
    -91208163, -91111337, -91014498, -90917645, -90820779, -90723900, -90627007, -90530101,
    -90433181, -90336249, -90239303, -90142344, -90045371, -89948385, -89851386, -89754374,
    -89657349, -89560310, -89463258, -89366194, -89269115, -89172024, -89074920, -88977803,
    -88880672, -88783529, -88686372, -88589202, -88492020, -88394824, -88297615, -88200394,
    -88103159, -88005911, -87908651, -87811377, -87714091, -87616792, -87519480, -87422155,
    -87324817, -87227466, -87130102, -87032726, -86935337, -86837935, -86740520, -86643093,
    -86545652, -86448199, -86350734, -86253255, -86155764, -86058260, -85960744, -85863215,
    -85765673, -85668119, -85570552, -85472973, -85375381, -85277776, -85180159, -85082529,
    -84984887, -84887232, -84789565, -84691886, -84594194, -84496489, -84398772, -84301043,
    -84203301, -84105547, -84007780, -83910002, -83812210, -83714407, -83616591, -83518763,
    -83420922, -83323070, -83225205, -83127328, -83029438, -82931536, -82833623, -82735697,
    -82637759, -82539808, -82441846, -82343871, -82245884, -82147886, -82049875, -81951852,
    -81853817, -81755770, -81657711, -81559640, -81461557, -81363462, -81265355, -81167236,
    -81069105, -80970962, -80872807, -80774641, -80676462, -80578272, -80480069, -80381855,
    -80283630, -80185392, -80087142, -79988881, -79890608, -79792323, -79694027, -79595719,
    -79497399, -79399067, -79300724, -79202369, -79104002, -79005624, -78907234, -78808833,
    -78710420, -78611995, -78513559, -78415111, -78316652, -78218181, -78119699, -78021205,
    -77922700, -77824183, -77725655, -77627115, -77528564, -77430002, -77331428, -77232843,
    -77134246, -77035638, -76937019, -76838389, -76739747, -76641094, -76542429, -76443754,
    -76345067, -76246369, -76147660, -76048939, -75950207, -75851464, -75752710, -75653945,
    -75555169, -75456382, -75357583, -75258773, -75159953, -75061121, -74962278, -74863425,
    -74764560, -74665684, -74566797, -74467900, -74368991, -74270071, -74171141, -74072199,
    -73973247, -73874284, -73775310, -73676325, -73577329, -73478322, -73379305, -73280277,
    -73181238, -73082188, -72983128, -72884056, -72784975, -72685882, -72586779, -72487665,
    -72388540, -72289405, -72190259, -72091102, -71991935, -71892757, -71793569, -71694370,
    -71595161, -71495941, -71396710, -71297469, -71198218, -71098956, -70999684, -70900401,
    -70801108, -70701804, -70602490, -70503165, -70403831, -70304485, -70205130, -70105764,
    -70006388, -69907002, -69807605, -69708198, -69608781, -69509353, -69409915, -69310468,
    -69211009, -69111541, -69012063, -68912574, -68813075, -68713567, -68614048, -68514519,
    -68414980, -68315430, -68215871, -68116302, -68016723, -67917133, -67817534, -67717925,
    -67618306, -67518677, -67419037, -67319388, -67219730, -67120061, -67020382, -66920694,
    -66820995, -66721287, -66621569, -66521841, -66422104, -66322357, -66222599, -66122833,
    -66023056, -65923270, -65823474, -65723668, -65623853, -65524028, -65424193, -65324349,
    -65224495, -65124632, -65024759, -64924876, -64824984, -64725083, -64625172, -64525251,
    -64425321, -64325381, -64225432, -64125474, -64025506, -63925528, -63825541, -63725545,
    -63625540, -63525525, -63425501, -63325467, -63225424, -63125372, -63025311, -62925240,
    -62825160, -62725071, -62624972, -62524865, -62424748, -62324622, -62224486, -62124342,
    -62024189, -61924026, -61823854, -61723674, -61623484, -61523285, -61423077, -61322860,
    -61222634, -61122399, -61022155, -60921902, -60821640, -60721369, -60621089, -60520800,
    -60420502, -60320196, -60219880, -60119556, -60019223, -59918881, -59818530, -59718171,
    -59617802, -59517425, -59417039, -59316645, -59216242, -59115830, -59015409, -58914979,
    -58814541, -58714095, -58613639, -58513175, -58412703, -58312222, -58211732, -58111233,
    -58010727, -57910211, -57809687, -57709155, -57608614, -57508065, -57407507, -57306941,
    -57206366, -57105783, -57005191, -56904591, -56803983, -56703367, -56602742, -56502108,
    -56401467, -56300817, -56200159, -56099492, -55998818, -55898135, -55797444, -55696744,
    -55596037, -55495321, -55394597, -55293865, -55193125, -55092377, -54991620, -54890856,
    -54790083, -54689303, -54588514, -54487718, -54386913, -54286100, -54185280, -54084451,
    -53983614, -53882770, -53781917, -53681057, -53580189, -53479313, -53378429, -53277537,
    -53176637, -53075730, -52974814, -52873891, -52772960, -52672022, -52571075, -52470121,
    -52369160, -52268190, -52167213, -52066228, -51965235, -51864235, -51763227, -51662212,
    -51561189, -51460158, -51359120, -51258074, -51157021, -51055960, -50954892, -50853816,
    -50752733, -50651642, -50550544, -50449439, -50348326, -50247205, -50146077, -50044942,
    -49943799, -49842650, -49741492, -49640328, -49539156, -49437977, -49336790, -49235597,
    -49134396, -49033188, -48931972, -48830750, -48729520, -48628283, -48527039, -48425788,
    -48324530, -48223264, -48121992, -48020712, -47919426, -47818132, -47716831, -47615523,
    -47514209, -47412887, -47311558, -47210223, -47108880, -47007530, -46906174, -46804811,
    -46703440, -46602063, -46500679, -46399289, -46297891, -46196487, -46095075, -45993657,
    -45892233, -45790801, -45689363, -45587918, -45486466, -45385008, -45283543, -45182071,
    -45080593, -44979108, -44877616, -44776118, -44674613, -44573102, -44471584, -44370060,
    -44268529, -44166991, -44065447, -43963897, -43862340, -43760777, -43659207, -43557631,
    -43456048, -43354459, -43252864, -43151262, -43049654, -42948039, -42846419, -42744791,
    -42643158, -42541519, -42439873, -42338221, -42236562, -42134898, -42033227, -41931550,
    -41829867, -41728178, -41626482, -41524781, -41423073, -41321360, -41219640, -41117914,
    -41016182, -40914444, -40812700, -40710950, -40609194, -40507433, -40405665, -40303891,
    -40202111, -40100326, -39998534, -39896737, -39794933, -39693124, -39591309, -39489488,
    -39387662, -39285829, -39183991, -39082147, -38980298, -38878442, -38776581, -38674714,
    -38572842, -38470964, -38369080, -38267190, -38165295, -38063394, -37961488, -37859576,
    -37757659, -37655736, -37553807, -37451873, -37349933, -37247988, -37146038, -37044082,
    -36942120, -36840153, -36738181, -36636203, -36534220, -36432231, -36330238, -36228238,
    -36126234, -36024224, -35922209, -35820188, -35718163, -35616132, -35514096, -35412054,
    -35310008, -35207956, -35105899, -35003837, -34901769, -34799697, -34697619, -34595537,
    -34493449, -34391356, -34289258, -34187155, -34085047, -33982934, -33880817, -33778694,
    -33676566, -33574433, -33472295, -33370152, -33268005, -33165852, -33063695, -32961533,
    -32859365, -32757193, -32655017, -32552835, -32450649, -32348458, -32246262, -32144061,
    -32041856, -31939646, -31837431, -31735212, -31632988, -31530759, -31428525, -31326287,
    -31224045, -31121798, -31019546, -30917289, -30815028, -30712763, -30610493, -30508219,
    -30405940, -30303656, -30201368, -30099076, -29996779, -29894478, -29792173, -29689863,
    -29587548, -29485230, -29382907, -29280580, -29178248, -29075912, -28973572, -28871227,
    -28768879, -28666526, -28564169, -28461807, -28359442, -28257072, -28154698, -28052320,
    -27949938, -27847552, -27745162, -27642767, -27540369, -27437966, -27335560, -27233149,
    -27130735, -27028316, -26925894, -26823467, -26721037, -26618602, -26516164, -26413722,
    -26311276, -26208826, -26106372, -26003914, -25901453, -25798988, -25696519, -25594046,
    -25491569, -25389089, -25286605, -25184117, -25081625, -24979130, -24876631, -24774129,
    -24671623, -24569113, -24466599, -24364082, -24261562, -24159038, -24056510, -23953979,
    -23851444, -23748906, -23646364, -23543819, -23441270, -23338718, -23236162, -23133603,
    -23031041, -22928475, -22825906, -22723333, -22620757, -22518178, -22415596, -22313010,
    -22210421, -22107828, -22005233, -21902634, -21800032, -21697426, -21594818, -21492206,
    -21389592, -21286974, -21184353, -21081728, -20979101, -20876471, -20773837, -20671201,
    -20568561, -20465919, -20363273, -20260624, -20157973, -20055318, -19952661, -19850000,
    -19747337, -19644671, -19542002, -19439330, -19336655, -19233977, -19131297, -19028613,
    -18925927, -18823238, -18720547, -18617852, -18515155, -18412455, -18309753, -18207047,
    -18104339, -18001629, -17898915, -17796199, -17693481, -17590760, -17488036, -17385310,
    -17282581, -17179849, -17077116, -16974379, -16871640, -16768899, -16666155, -16563409,
    -16460660, -16357909, -16255155, -16152399, -16049641, -15946880, -15844117, -15741352,
    -15638584, -15535814, -15433041, -15330267, -15227490, -15124711, -15021930, -14919146,
    -14816361, -14713573, -14610783, -14507991, -14405196, -14302400, -14199601, -14096801,
    -13993998, -13891193, -13788386, -13685578, -13582767, -13479954, -13377139, -13274322,
    -13171504, -13068683, -12965860, -12863036, -12760209, -12657381, -12554551, -12451719,
    -12348885, -12246050, -12143212, -12040373, -11937532, -11834689, -11731845, -11628998,
    -11526151, -11423301, -11320450, -11217597, -11114742, -11011886, -10909028, -10806169,
    -10703307, -10600445, -10497581, -10394715, -10291848, -10188979, -10086109, -9983237,
    -9880364, -9777489, -9674613, -9571735, -9468856, -9365976, -9263094, -9160211,
    -9057327, -8954441, -8851554, -8748666, -8645776, -8542885, -8439993, -8337099,
    -8234205, -8131309, -8028412, -7925514, -7822614, -7719714, -7616812, -7513909,
    -7411005, -7308100, -7205194, -7102287, -6999379, -6896470, -6793559, -6690648,
    -6587736, -6484823, -6381909, -6278993, -6176077, -6073161, -5970243, -5867324,
    -5764405, -5661484, -5558563, -5455641, -5352718, -5249794, -5146870, -5043945,
    -4941019, -4838092, -4735165, -4632237, -4529308, -4426379, -4323449, -4220518,
    -4117587, -4014655, -3911722, -3808789, -3705856, -3602922, -3499987, -3397052,
    -3294116, -3191180, -3088243, -2985306, -2882368, -2779430, -2676492, -2573553,
    -2470614, -2367675, -2264735, -2161795, -2058854, -1955913, -1852972, -1750031,
    -1647089, -1544147, -1441205, -1338263, -1235320, -1132377, -1029435, -926492,
    -823548, -720605, -617662, -514718, -411775, -308831, -205887, -102944,
    0,
};

inline constexpr std::array<std::int32_t, 16384> kTanLutRawTrig = {
    0, 101, 201, 302, 402, 503, 603, 704,
    804, 905, 1005, 1106, 1206, 1307, 1407, 1508,
    1609, 1709, 1810, 1910, 2011, 2111, 2212, 2312,
    2413, 2513, 2614, 2714, 2815, 2916, 3016, 3117,
    3217, 3318, 3418, 3519, 3619, 3720, 3820, 3921,
    4022, 4122, 4223, 4323, 4424, 4524, 4625, 4725,
    4826, 4927, 5027, 5128, 5228, 5329, 5429, 5530,
    5631, 5731, 5832, 5932, 6033, 6134, 6234, 6335,
    6435, 6536, 6636, 6737, 6838, 6938, 7039, 7139,
    7240, 7341, 7441, 7542, 7643, 7743, 7844, 7944,
    8045, 8146, 8246, 8347, 8448, 8548, 8649, 8749,
    8850, 8951, 9051, 9152, 9253, 9353, 9454, 9555,
    9655, 9756, 9857, 9957, 10058, 10159, 10259, 10360,
    10461, 10561, 10662, 10763, 10864, 10964, 11065, 11166,
    11266, 11367, 11468, 11569, 11669, 11770, 11871, 11971,
    12072, 12173, 12274, 12374, 12475, 12576, 12677, 12778,
    12878, 12979, 13080, 13181, 13281, 13382, 13483, 13584,
    13685, 13785, 13886, 13987, 14088, 14189, 14290, 14390,
    14491, 14592, 14693, 14794, 14895, 14995, 15096, 15197,
    15298, 15399, 15500, 15601, 15702, 15802, 15903, 16004,
    16105, 16206, 16307, 16408, 16509, 16610, 16711, 16812,
    16913, 17014, 17115, 17215, 17316, 17417, 17518, 17619,
    17720, 17821, 17922, 18023, 18124, 18225, 18326, 18427,
    18528, 18629, 18731, 18832, 18933, 19034, 19135, 19236,
    19337, 19438, 19539, 19640, 19741, 19842, 19943, 20045,
    20146, 20247, 20348, 20449, 20550, 20651, 20753, 20854,
    20955, 21056, 21157, 21258, 21360, 21461, 21562, 21663,
    21764, 21866, 21967, 22068, 22169, 22271, 22372, 22473,
    22574, 22676, 22777, 22878, 22980, 23081, 23182, 23284,
    23385, 23486, 23588, 23689, 23790, 23892, 23993, 24094,
    24196, 24297, 24399, 24500, 24601, 24703, 24804, 24906,
    25007, 25109, 25210, 25311, 25413, 25514, 25616, 25717,
    25819, 25920, 26022, 26123, 26225, 26327, 26428, 26530,
    26631, 26733, 26834, 26936, 27038, 27139, 27241, 27342,
    27444, 27546, 27647, 27749, 27851, 27952, 28054, 28156,
    28257, 28359, 28461, 28562, 28664, 28766, 28868, 28969,
    29071, 29173, 29275, 29377, 29478, 29580, 29682, 29784,
    29886, 29987, 30089, 30191, 30293, 30395, 30497, 30599,
    30701, 30803, 30904, 31006, 31108, 31210, 31312, 31414,
    31516, 31618, 31720, 31822, 31924, 32026, 32128, 32230,
    32332, 32434, 32537, 32639, 32741, 32843, 32945, 33047,
    33149, 33251, 33353, 33456, 33558, 33660, 33762, 33864,
    33967, 34069, 34171, 34273, 34376, 34478, 34580, 34682,
    34785, 34887, 34989, 35092, 35194, 35296, 35399, 35501,
    35603, 35706, 35808, 35911, 36013, 36115, 36218, 36320,
    36423, 36525, 36628, 36730, 36833, 36935, 37038, 37140,
    37243, 37346, 37448, 37551, 37653, 37756, 37859, 37961,
    38064, 38166, 38269, 38372, 38475, 38577, 38680, 38783,
    38885, 38988, 39091, 39194, 39296, 39399, 39502, 39605,
    39708, 39811, 39913, 40016, 40119, 40222, 40325, 40428,
    40531, 40634, 40737, 40840, 40943, 41046, 41149, 41252,
    41355, 41458, 41561, 41664, 41767, 41870, 41973, 42076,
    42179, 42282, 42386, 42489, 42592, 42695, 42798, 42902,
    43005, 43108, 43211, 43315, 43418, 43521, 43624, 43728,
    43831, 43934, 44038, 44141, 44245, 44348, 44451, 44555,
    44658, 44762, 44865, 44969, 45072, 45176, 45279, 45383,
    45486, 45590, 45693, 45797, 45901, 46004, 46108, 46212,
    46315, 46419, 46523, 46626, 46730, 46834, 46937, 47041,
    47145, 47249, 47353, 47456, 47560, 47664, 47768, 47872,
    47976, 48080, 48184, 48287, 48391, 48495, 48599, 48703,
    48807, 48911, 49015, 49119, 49224, 49328, 49432, 49536,
    49640, 49744, 49848, 49952, 50057, 50161, 50265, 50369,
    50474, 50578, 50682, 50786, 50891, 50995, 51099, 51204,
    51308, 51413, 51517, 51621, 51726, 51830, 51935, 52039,
    52144, 52248, 52353, 52457, 52562, 52666, 52771, 52876,
    52980, 53085, 53190, 53294, 53399, 53504, 53608, 53713,
    53818, 53923, 54027, 54132, 54237, 54342, 54447, 54552,
    54657, 54761, 54866, 54971, 55076, 55181, 55286, 55391,
    55496, 55601, 55706, 55811, 55917, 56022, 56127, 56232,
    56337, 56442, 56548, 56653, 56758, 56863, 56969, 57074,
    57179, 57284, 57390, 57495, 57600, 57706, 57811, 57917,
    58022, 58128, 58233, 58339, 58444, 58550, 58655, 58761,
    58866, 58972, 59078, 59183, 59289, 59395, 59500, 59606,
    59712, 59818, 59923, 60029, 60135, 60241, 60347, 60452,
    60558, 60664, 60770, 60876, 60982, 61088, 61194, 61300,
    61406, 61512, 61618, 61724, 61830, 61937, 62043, 62149,
    62255, 62361, 62468, 62574, 62680, 62786, 62893, 62999,
    63105, 63212, 63318, 63425, 63531, 63637, 63744, 63850,
    63957, 64063, 64170, 64276, 64383, 64490, 64596, 64703,
    64810, 64916, 65023, 65130, 65236, 65343, 65450, 65557,
    65664, 65771, 65877, 65984, 66091, 66198, 66305, 66412,
    66519, 66626, 66733, 66840, 66947, 67054, 67161, 67269,
    67376, 67483, 67590, 67697, 67805, 67912, 68019, 68126,
    68234, 68341, 68449, 68556, 68663, 68771, 68878, 68986,
    69093, 69201, 69308, 69416, 69523, 69631, 69739, 69846,
    69954, 70062, 70169, 70277, 70385, 70493, 70601, 70708,
    70816, 70924, 71032, 71140, 71248, 71356, 71464, 71572,
    71680, 71788, 71896, 72004, 72112, 72220, 72329, 72437,
    72545, 72653, 72762, 72870, 72978, 73086, 73195, 73303,
    73412, 73520, 73628, 73737, 73845, 73954, 74063, 74171,
    74280, 74388, 74497, 74606, 74714, 74823, 74932, 75040,
    75149, 75258, 75367, 75476, 75585, 75694, 75802, 75911,
    76020, 76129, 76238, 76347, 76456, 76566, 76675, 76784,
    76893, 77002, 77111, 77221, 77330, 77439, 77549, 77658,
    77767, 77877, 77986, 78095, 78205, 78314, 78424, 78534,
    78643, 78753, 78862, 78972, 79082, 79191, 79301, 79411,
    79521, 79630, 79740, 79850, 79960, 80070, 80180, 80290,
    80400, 80510, 80620, 80730, 80840, 80950, 81060, 81170,
    81280, 81391, 81501, 81611, 81721, 81832, 81942, 82052,
    82163, 82273, 82384, 82494, 82605, 82715, 82826, 82936,
    83047, 83157, 83268, 83379, 83490, 83600, 83711, 83822,
    83933, 84044, 84154, 84265, 84376, 84487, 84598, 84709,
    84820, 84931, 85042, 85154, 85265, 85376, 85487, 85598,
    85710, 85821, 85932, 86044, 86155, 86266, 86378, 86489,
    86601, 86712, 86824, 86935, 87047, 87159, 87270, 87382,
    87494, 87605, 87717, 87829, 87941, 88053, 88165, 88276,
    88388, 88500, 88612, 88724, 88836, 88949, 89061, 89173,
    89285, 89397, 89509, 89622, 89734, 89846, 89959, 90071,
    90183, 90296, 90408, 90521, 90633, 90746, 90859, 90971,
    91084, 91197, 91309, 91422, 91535, 91648, 91760, 91873,
    91986, 92099, 92212, 92325, 92438, 92551, 92664, 92777,
    92890, 93004, 93117, 93230, 93343, 93457, 93570, 93683,
    93797, 93910, 94023, 94137, 94250, 94364, 94478, 94591,
    94705, 94819, 94932, 95046, 95160, 95273, 95387, 95501,
    95615, 95729, 95843, 95957, 96071, 96185, 96299, 96413,
    96527, 96642, 96756, 96870, 96984, 97099, 97213, 97327,
    97442, 97556, 97671, 97785, 97900, 98014, 98129, 98243,
    98358, 98473, 98588, 98702, 98817, 98932, 99047, 99162,
    99277, 99392, 99507, 99622, 99737, 99852, 99967, 100082,
    100197, 100313, 100428, 100543, 100658, 100774, 100889, 101005,
    101120, 101236, 101351, 101467, 101582, 101698, 101814, 101929,
    102045, 102161, 102277, 102393, 102508, 102624, 102740, 102856,
    102972, 103088, 103204, 103321, 103437, 103553, 103669, 103786,
    103902, 104018, 104135, 104251, 104367, 104484, 104600, 104717,
    104834, 104950, 105067, 105184, 105300, 105417, 105534, 105651,
    105768, 105884, 106001, 106118, 106235, 106352, 106470, 106587,
    106704, 106821, 106938, 107056, 107173, 107290, 107408, 107525,
    107643, 107760, 107878, 107995, 108113, 108230, 108348, 108466,
    108584, 108701, 108819, 108937, 109055, 109173, 109291, 109409,
    109527, 109645, 109763, 109881, 110000, 110118, 110236, 110355,
    110473, 110591, 110710, 110828, 110947, 111065, 111184, 111303,
    111421, 111540, 111659, 111777, 111896, 112015, 112134, 112253,
    112372, 112491, 112610, 112729, 112848, 112967, 113087, 113206,
    113325, 113445, 113564, 113683, 113803, 113922, 114042, 114161,
    114281, 114401, 114520, 114640, 114760, 114880, 115000, 115120,
    115239, 115359, 115479, 115600, 115720, 115840, 115960, 116080,
    116200, 116321, 116441, 116561, 116682, 116802, 116923, 117043,
    117164, 117285, 117405, 117526, 117647, 117768, 117888, 118009,
    118130, 118251, 118372, 118493, 118614, 118736, 118857, 118978,
    119099, 119220, 119342, 119463, 119585, 119706, 119828, 119949,
    120071, 120192, 120314, 120436, 120558, 120679, 120801, 120923,
    121045, 121167, 121289, 121411, 121533, 121655, 121778, 121900,
    122022, 122145, 122267, 122389, 122512, 122634, 122757, 122880,
    123002, 123125, 123248, 123370, 123493, 123616, 123739, 123862,
    123985, 124108, 124231, 124354, 124477, 124601, 124724, 124847,
    124970, 125094, 125217, 125341, 125464, 125588, 125712, 125835,
    125959, 126083, 126207, 126330, 126454, 126578, 126702, 126826,
    126950, 127074, 127199, 127323, 127447, 127571, 127696, 127820,
    127945, 128069, 128194, 128318, 128443, 128568, 128692, 128817,
    128942, 129067, 129192, 129317, 129442, 129567, 129692, 129817,
    129942, 130068, 130193, 130318, 130444, 130569, 130695, 130820,
    130946, 131071, 131197, 131323, 131449, 131574, 131700, 131826,
    131952, 132078, 132204, 132330, 132457, 132583, 132709, 132835,
    132962, 133088, 133215, 133341, 133468, 133594, 133721, 133848,
    133975, 134101, 134228, 134355, 134482, 134609, 134736, 134863,
    134990, 135118, 135245, 135372, 135500, 135627, 135754, 135882,
    136010, 136137, 136265, 136393, 136520, 136648, 136776, 136904,
    137032, 137160, 137288, 137416, 137544, 137673, 137801, 137929,
    138058, 138186, 138315, 138443, 138572, 138700, 138829, 138958,
    139087, 139215, 139344, 139473, 139602, 139731, 139860, 139990,
    140119, 140248, 140377, 140507, 140636, 140766, 140895, 141025,
    141155, 141284, 141414, 141544, 141674, 141804, 141934, 142064,
    142194, 142324, 142454, 142584, 142715, 142845, 142975, 143106,
    143236, 143367, 143498, 143628, 143759, 143890, 144021, 144152,
    144282, 144414, 144545, 144676, 144807, 144938, 145069, 145201,
    145332, 145464, 145595, 145727, 145858, 145990, 146122, 146254,
    146385, 146517, 146649, 146781, 146913, 147045, 147178, 147310,
    147442, 147575, 147707, 147839, 147972, 148105, 148237, 148370,
    148503, 148636, 148768, 148901, 149034, 149167, 149301, 149434,
    149567, 149700, 149834, 149967, 150100, 150234, 150368, 150501,
    150635, 150769, 150902, 151036, 151170, 151304, 151438, 151572,
    151707, 151841, 151975, 152109, 152244, 152378, 152513, 152647,
    152782, 152917, 153052, 153186, 153321, 153456, 153591, 153726,
    153861, 153997, 154132, 154267, 154403, 154538, 154674, 154809,
    154945, 155080, 155216, 155352, 155488, 155624, 155760, 155896,
    156032, 156168, 156304, 156441, 156577, 156713, 156850, 156986,
    157123, 157260, 157396, 157533, 157670, 157807, 157944, 158081,
    158218, 158355, 158493, 158630, 158767, 158905, 159042, 159180,
    159318, 159455, 159593, 159731, 159869, 160007, 160145, 160283,
    160421, 160559, 160697, 160836, 160974, 161113, 161251, 161390,
    161528, 161667, 161806, 161945, 162084, 162223, 162362, 162501,
    162640, 162779, 162919, 163058, 163198, 163337, 163477, 163616,
    163756, 163896, 164036, 164176, 164316, 164456, 164596, 164736,
    164876, 165017, 165157, 165297, 165438, 165579, 165719, 165860,
    166001, 166142, 166283, 166424, 166565, 166706, 166847, 166988,
    167130, 167271, 167413, 167554, 167696, 167838, 167979, 168121,
    168263, 168405, 168547, 168689, 168832, 168974, 169116, 169259,
    169401, 169544, 169686, 169829, 169972, 170114, 170257, 170400,
    170543, 170686, 170830, 170973, 171116, 171260, 171403, 171547,
    171690, 171834, 171978, 172122, 172266, 172409, 172554, 172698,
    172842, 172986, 173130, 173275, 173419, 173564, 173709, 173853,
    173998, 174143, 174288, 174433, 174578, 174723, 174868, 175014,
    175159, 175304, 175450, 175596, 175741, 175887, 176033, 176179,
    176325, 176471, 176617, 176763, 176909, 177056, 177202, 177349,
    177495, 177642, 177789, 177935, 178082, 178229, 178376, 178523,
    178671, 178818, 178965, 179113, 179260, 179408, 179555, 179703,
    179851, 179999, 180147, 180295, 180443, 180591, 180739, 180888,
    181036, 181185, 181333, 181482, 181631, 181780, 181929, 182078,
    182227, 182376, 182525, 182674, 182824, 182973, 183123, 183272,
    183422, 183572, 183722, 183872, 184022, 184172, 184322, 184472,
    184623, 184773, 184924, 185074, 185225, 185376, 185526, 185677,
    185828, 185979, 186131, 186282, 186433, 186585, 186736, 186888,
    187039, 187191, 187343, 187495, 187647, 187799, 187951, 188103,
    188256, 188408, 188561, 188713, 188866, 189019, 189172, 189324,
    189477, 189631, 189784, 189937, 190090, 190244, 190397, 190551,
    190705, 190858, 191012, 191166, 191320, 191474, 191629, 191783,
    191937, 192092, 192246, 192401, 192556, 192710, 192865, 193020,
    193175, 193331, 193486, 193641, 193797, 193952, 194108, 194263,
    194419, 194575, 194731, 194887, 195043, 195199, 195356, 195512,
    195669, 195825, 195982, 196139, 196296, 196453, 196610, 196767,
    196924, 197081, 197239, 197396, 197554, 197711, 197869, 198027,
    198185, 198343, 198501, 198659, 198818, 198976, 199135, 199293,
    199452, 199611, 199769, 199928, 200087, 200247, 200406, 200565,
    200725, 200884, 201044, 201203, 201363, 201523, 201683, 201843,
    202003, 202164, 202324, 202484, 202645, 202806, 202966, 203127,
    203288, 203449, 203610, 203772, 203933, 204094, 204256, 204417,
    204579, 204741, 204903, 205065, 205227, 205389, 205551, 205714,
    205876, 206039, 206202, 206364, 206527, 206690, 206853, 207017,
    207180, 207343, 207507, 207670, 207834, 207998, 208162, 208326,
    208490, 208654, 208818, 208982, 209147, 209311, 209476, 209641,
    209806, 209971, 210136, 210301, 210466, 210632, 210797, 210963,
    211128, 211294, 211460, 211626, 211792, 211958, 212125, 212291,
    212458, 212624, 212791, 212958, 213125, 213292, 213459, 213626,
    213793, 213961, 214128, 214296, 214464, 214632, 214800, 214968,
    215136, 215304, 215473, 215641, 215810, 215979, 216147, 216316,
    216485, 216654, 216824, 216993, 217163, 217332, 217502, 217672,
    217842, 218012, 218182, 218352, 218522, 218693, 218863, 219034,
    219205, 219376, 219546, 219718, 219889, 220060, 220232, 220403,
    220575, 220747, 220918, 221090, 221262, 221435, 221607, 221779,
    221952, 222125, 222297, 222470, 222643, 222816, 222990, 223163,
    223336, 223510, 223684, 223857, 224031, 224205, 224379, 224554,
    224728, 224902, 225077, 225252, 225427, 225601, 225777, 225952,
    226127, 226302, 226478, 226653, 226829, 227005, 227181, 227357,
    227533, 227710, 227886, 228063, 228239, 228416, 228593, 228770,
    228947, 229125, 229302, 229479, 229657, 229835, 230013, 230191,
    230369, 230547, 230725, 230904, 231082, 231261, 231440, 231619,
    231798, 231977, 232157, 232336, 232516, 232695, 232875, 233055,
    233235, 233415, 233595, 233776, 233956, 234137, 234318, 234499,
    234680, 234861, 235042, 235224, 235405, 235587, 235769, 235951,
    236133, 236315, 236497, 236679, 236862, 237045, 237227, 237410,
    237593, 237777, 237960, 238143, 238327, 238511, 238694, 238878,
    239062, 239247, 239431, 239615, 239800, 239985, 240170, 240355,
    240540, 240725, 240910, 241096, 241281, 241467, 241653, 241839,
    242025, 242212, 242398, 242585, 242771, 242958, 243145, 243332,
    243519, 243707, 243894, 244082, 244270, 244457, 244645, 244834,
    245022, 245210, 245399, 245588, 245776, 245965, 246154, 246344,
    246533, 246723, 246912, 247102, 247292, 247482, 247672, 247863,
    248053, 248244, 248434, 248625, 248816, 249007, 249199, 249390,
    249582, 249774, 249965, 250157, 250350, 250542, 250734, 250927,
    251120, 251312, 251505, 251699, 251892, 252085, 252279, 252473,
    252666, 252860, 253055, 253249, 253443, 253638, 253833, 254027,
    254222, 254418, 254613, 254808, 255004, 255200, 255396, 255592,
    255788, 255984, 256180, 256377, 256574, 256771, 256968, 257165,
    257362, 257560, 257758, 257955, 258153, 258351, 258550, 258748,
    258947, 259145, 259344, 259543, 259742, 259942, 260141, 260341,
    260540, 260740, 260940, 261141, 261341, 261542, 261742, 261943,
    262144, 262345, 262546, 262748, 262949, 263151, 263353, 263555,
    263757, 263960, 264162, 264365, 264568, 264771, 264974, 265177,
    265381, 265585, 265788, 265992, 266196, 266401, 266605, 266810,
    267014, 267219, 267424, 267630, 267835, 268041, 268246, 268452,
    268658, 268864, 269071, 269277, 269484, 269691, 269898, 270105,
    270312, 270520, 270728, 270935, 271143, 271352, 271560, 271768,
    271977, 272186, 272395, 272604, 272813, 273023, 273233, 273442,
    273652, 273863, 274073, 274283, 274494, 274705, 274916, 275127,
    275338, 275550, 275762, 275974, 276186, 276398, 276610, 276823,
    277035, 277248, 277461, 277675, 277888, 278102, 278315, 278529,
    278743, 278958, 279172, 279387, 279602, 279817, 280032, 280247,
    280463, 280678, 280894, 281110, 281326, 281543, 281759, 281976,
    282193, 282410, 282628, 282845, 283063, 283281, 283499, 283717,
    283935, 284154, 284372, 284591, 284810, 285030, 285249, 285469,
    285689, 285909, 286129, 286349, 286570, 286791, 287012, 287233,
    287454, 287676, 287897, 288119, 288341, 288563, 288786, 289009,
    289231, 289454, 289678, 289901, 290124, 290348, 290572, 290796,
    291021, 291245, 291470, 291695, 291920, 292145, 292371, 292596,
    292822, 293048, 293275, 293501, 293728, 293955, 294182, 294409,
    294636, 294864, 295092, 295320, 295548, 295776, 296005, 296234,
    296463, 296692, 296921, 297151, 297381, 297611, 297841, 298071,
    298302, 298533, 298764, 298995, 299226, 299458, 299690, 299922,
    300154, 300387, 300619, 300852, 301085, 301318, 301552, 301785,
    302019, 302253, 302488, 302722, 302957, 303192, 303427, 303662,
    303898, 304133, 304369, 304606, 304842, 305079, 305315, 305552,
    305790, 306027, 306265, 306503, 306741, 306979, 307217, 307456,
    307695, 307934, 308173, 308413, 308653, 308893, 309133, 309374,
    309614, 309855, 310096, 310337, 310579, 310821, 311063, 311305,
    311547, 311790, 312033, 312276, 312519, 312763, 313006, 313250,
    313495, 313739, 313984, 314229, 314474, 314719, 314965, 315210,
    315456, 315703, 315949, 316196, 316443, 316690, 316937, 317185,
    317432, 317681, 317929, 318177, 318426, 318675, 318924, 319174,
    319423, 319673, 319923, 320174, 320424, 320675, 320926, 321178,
    321429, 321681, 321933, 322185, 322438, 322691, 322944, 323197,
    323450, 323704, 323958, 324212, 324467, 324721, 324976, 325231,
    325487, 325742, 325998, 326254, 326511, 326767, 327024, 327281,
    327539, 327796, 328054, 328312, 328570, 328829, 329088, 329347,
    329606, 329866, 330126, 330386, 330646, 330907, 331168, 331429,
    331690, 331952, 332214, 332476, 332738, 333001, 333264, 333527,
    333790, 334054, 334318, 334582, 334846, 335111, 335376, 335641,
    335906, 336172, 336438, 336704, 336971, 337238, 337505, 337772,
    338040, 338307, 338576, 338844, 339113, 339381, 339651, 339920,
    340190, 340460, 340730, 341000, 341271, 341542, 341814, 342085,
    342357, 342629, 342902, 343174, 343447, 343720, 343994, 344268,
    344542, 344816, 345091, 345366, 345641, 345916, 346192, 346468,
    346744, 347021, 347298, 347575, 347852, 348130, 348408, 348686,
    348965, 349243, 349523, 349802, 350082, 350362, 350642, 350922,
    351203, 351484, 351766, 352047, 352329, 352612, 352894, 353177,
    353460, 353744, 354027, 354311, 354596, 354880, 355165, 355451,
    355736, 356022, 356308, 356594, 356881, 357168, 357455, 357743,
    358031, 358319, 358608, 358896, 359186, 359475, 359765, 360055,
    360345, 360636, 360927, 361218, 361509, 361801, 362094, 362386,
    362679, 362972, 363265, 363559, 363853, 364148, 364442, 364737,
    365033, 365328, 365624, 365920, 366217, 366514, 366811, 367109,
    367406, 367705, 368003, 368302, 368601, 368900, 369200, 369500,
    369801, 370101, 370403, 370704, 371006, 371308, 371610, 371913,
    372216, 372519, 372823, 373127, 373431, 373736, 374041, 374346,
    374652, 374958, 375265, 375571, 375878, 376186, 376493, 376802,
    377110, 377419, 377728, 378037, 378347, 378657, 378968, 379278,
    379590, 379901, 380213, 380525, 380838, 381150, 381464, 381777,
    382091, 382405, 382720, 383035, 383350, 383666, 383982, 384299,
    384615, 384932, 385250, 385568, 385886, 386205, 386523, 386843,
    387162, 387482, 387803, 388123, 388444, 388766, 389088, 389410,
    389732, 390055, 390379, 390702, 391026, 391351, 391676, 392001,
    392326, 392652, 392978, 393305, 393632, 393959, 394287, 394615,
    394944, 395273, 395602, 395932, 396262, 396592, 396923, 397254,
    397586, 397918, 398250, 398583, 398916, 399250, 399583, 399918,
    400253, 400588, 400923, 401259, 401595, 401932, 402269, 402606,
    402944, 403283, 403621, 403960, 404300, 404640, 404980, 405320,
    405662, 406003, 406345, 406687, 407030, 407373, 407716, 408060,
    408405, 408749, 409095, 409440, 409786, 410133, 410479, 410827,
    411174, 411522, 411871, 412220, 412569, 412919, 413269, 413620,
    413971, 414322, 414674, 415026, 415379, 415732, 416086, 416440,
    416794, 417149, 417504, 417860, 418216, 418573, 418930, 419287,
    419645, 420004, 420363, 420722, 421082, 421442, 421802, 422163,
    422525, 422887, 423249, 423612, 423975, 424339, 424703, 425068,
    425433, 425798, 426164, 426531, 426898, 427265, 427633, 428001,
    428370, 428739, 429109, 429479, 429850, 430221, 430592, 430964,
    431337, 431710, 432083, 432457, 432831, 433206, 433581, 433957,
    434333, 434710, 435087, 435465, 435843, 436222, 436601, 436981,
    437361, 437741, 438123, 438504, 438886, 439269, 439652, 440035,
    440419, 440804, 441189, 441575, 441961, 442347, 442734, 443122,
    443510, 443898, 444287, 444677, 445067, 445457, 445849, 446240,
    446632, 447025, 447418, 447812, 448206, 448600, 448996, 449391,
    449788, 450184, 450582, 450979, 451378, 451777, 452176, 452576,
    452976, 453377, 453779, 454181, 454583, 454986, 455390, 455794,
    456199, 456604, 457010, 457416, 457823, 458231, 458639, 459047,
    459456, 459866, 460276, 460687, 461098, 461510, 461922, 462335,
    462749, 463163, 463578, 463993, 464409, 464825, 465242, 465659,
    466077, 466496, 466915, 467335, 467755, 468176, 468597, 469020,
    469442, 469865, 470289, 470714, 471139, 471564, 471990, 472417,
    472844, 473272, 473701, 474130, 474559, 474990, 475421, 475852,
    476284, 476717, 477150, 477584, 478019, 478454, 478889, 479326,
    479763, 480200, 480638, 481077, 481517, 481957, 482397, 482839,
    483281, 483723, 484166, 484610, 485054, 485499, 485945, 486391,
    486838, 487286, 487734, 488183, 488632, 489083, 489533, 489985,
    490437, 490890, 491343, 491797, 492252, 492707, 493163, 493620,
    494077, 494535, 494994, 495453, 495913, 496374, 496835, 497297,
    497760, 498223, 498687, 499152, 499617, 500083, 500550, 501017,
    501485, 501954, 502423, 502894, 503364, 503836, 504308, 504781,
    505255, 505729, 506204, 506680, 507156, 507634, 508111, 508590,
    509069, 509549, 510030, 510511, 510994, 511476, 511960, 512444,
    512929, 513415, 513902, 514389, 514877, 515366, 515855, 516345,
    516836, 517328, 517820, 518314, 518807, 519302, 519798, 520294,
    520791, 521288, 521787, 522286, 522786, 523287, 523788, 524291,
    524794, 525297, 525802, 526307, 526813, 527320, 527828, 528337,
    528846, 529356, 529867, 530378, 530891, 531404, 531918, 532433,
    532949, 533465, 533982, 534501, 535019, 535539, 536060, 536581,
    537103, 537626, 538150, 538674, 539200, 539726, 540253, 540781,
    541310, 541840, 542370, 542901, 543433, 543966, 544500, 545035,
    545570, 546107, 546644, 547182, 547721, 548261, 548802, 549343,
    549886, 550429, 550973, 551518, 552064, 552611, 553159, 553707,
    554257, 554807, 555359, 555911, 556464, 557018, 557573, 558128,
    558685, 559243, 559801, 560361, 560921, 561482, 562045, 562608,
    563172, 563737, 564303, 564869, 565437, 566006, 566576, 567146,
    567718, 568290, 568864, 569438, 570014, 570590, 571167, 571745,
    572325, 572905, 573486, 574068, 574651, 575235, 575821, 576407,
    576994, 577582, 578171, 578761, 579352, 579944, 580537, 581131,
    581726, 582322, 582919, 583518, 584117, 584717, 585318, 585920,
    586524, 587128, 587733, 588340, 588947, 589556, 590165, 590776,
    591387, 592000, 592614, 593229, 593845, 594462, 595080, 595699,
    596319, 596940, 597563, 598186, 598811, 599436, 600063, 600691,
    601320, 601950, 602581, 603213, 603847, 604481, 605117, 605754,
    606391, 607030, 607671, 608312, 608954, 609598, 610243, 610889,
    611536, 612184, 612833, 613484, 614135, 614788, 615442, 616098,
    616754, 617412, 618070, 618730, 619392, 620054, 620718, 621382,
    622048, 622716, 623384, 624054, 624724, 625397, 626070, 626744,
    627420, 628097, 628776, 629455, 630136, 630818, 631501, 632186,
    632872, 633559, 634247, 634937, 635628, 636320, 637013, 637708,
    638404, 639102, 639800, 640500, 641202, 641904, 642608, 643314,
    644020, 644728, 645438, 646148, 646860, 647574, 648288, 649004,
    649722, 650440, 651161, 651882, 652605, 653329, 654055, 654782,
    655510, 656240, 656972, 657704, 658438, 659174, 659911, 660649,
    661389, 662130, 662872, 663617, 664362, 665109, 665857, 666607,
    667359, 668111, 668866, 669621, 670379, 671137, 671898, 672659,
    673423, 674187, 674953, 675721, 676490, 677261, 678034, 678807,
    679583, 680360, 681138, 681918, 682700, 683483, 684268, 685054,
    685842, 686631, 687422, 688215, 689009, 689805, 690602, 691401,
    692202, 693004, 693808, 694614, 695421, 696230, 697040, 697853,
    698666, 699482, 700299, 701118, 701938, 702760, 703584, 704410,
    705237, 706066, 706897, 707729, 708563, 709399, 710237, 711076,
    711917, 712760, 713605, 714451, 715299, 716149, 717001, 717854,
    718710, 719567, 720426, 721286, 722149, 723013, 723880, 724748,
    725617, 726489, 727363, 728238, 729115, 729995, 730876, 731759,
    732643, 733530, 734419, 735309, 736202, 737096, 737992, 738891,
    739791, 740693, 741597, 742503, 743411, 744321, 745233, 746147,
    747063, 747981, 748901, 749823, 750747, 751673, 752602, 753532,
    754464, 755398, 756335, 757273, 758213, 759156, 760101, 761048,
    761996, 762947, 763901, 764856, 765813, 766773, 767735, 768698,
    769665, 770633, 771603, 772576, 773551, 774528, 775507, 776488,
    777472, 778458, 779446, 780437, 781429, 782424, 783421, 784421,
    785423, 786427, 787433, 788442, 789453, 790467, 791483, 792501,
    793521, 794544, 795569, 796597, 797627, 798660, 799694, 800732,
    801771, 802814, 803858, 804905, 805955, 807007, 808061, 809118,
    810178, 811240, 812305, 813372, 814441, 815513, 816588, 817665,
    818745, 819828, 820913, 822001, 823091, 824184, 825279, 826378,
    827479, 828582, 829688, 830797, 831909, 833023, 834140, 835260,
    836383, 837508, 838636, 839767, 840900, 842037, 843176, 844318,
    845463, 846610, 847761, 848914, 850070, 851230, 852392, 853556,
    854724, 855895, 857069, 858245, 859425, 860607, 861793, 862981,
    864173, 865367, 866565, 867766, 868969, 870176, 871386, 872599,
    873815, 875034, 876256, 877481, 878710, 879942, 881176, 882415,
    883656, 884900, 886148, 887399, 888653, 889910, 891171, 892435,
    893702, 894973, 896247, 897524, 898805, 900089, 901377, 902667,
    903962, 905259, 906560, 907865, 909173, 910484, 911799, 913118,
    914440, 915766, 917095, 918428, 919764, 921104, 922447, 923794,
    925145, 926500, 927858, 929220, 930585, 931955, 933328, 934704,
    936085, 937469, 938857, 940249, 941645, 943045, 944448, 945855,
    947267, 948682, 950101, 951524, 952951, 954382, 955817, 957256,
    958699, 960146, 961598, 963053, 964512, 965976, 967444, 968915,
    970391, 971872, 973356, 974845, 976338, 977835, 979336, 980842,
    982352, 983866, 985385, 986909, 988436, 989968, 991505, 993046,
    994591, 996141, 997695, 999254, 1000818, 1002386, 1003959, 1005536,
    1007118, 1008705, 1010296, 1011892, 1013493, 1015099, 1016709, 1018324,
    1019944, 1021569, 1023199, 1024833, 1026473, 1028117, 1029766, 1031421,
    1033080, 1034744, 1036414, 1038088, 1039768, 1041453, 1043142, 1044837,
    1046538, 1048243, 1049954, 1051669, 1053391, 1055117, 1056849, 1058586,
    1060329, 1062077, 1063830, 1065589, 1067353, 1069123, 1070899, 1072680,
    1074466, 1076259, 1078057, 1079860, 1081670, 1083485, 1085305, 1087132,
    1088964, 1090803, 1092647, 1094497, 1096353, 1098215, 1100083, 1101956,
    1103836, 1105723, 1107615, 1109513, 1111418, 1113328, 1115245, 1117168,
    1119098, 1121034, 1122976, 1124925, 1126880, 1128841, 1130809, 1132783,
    1134764, 1136752, 1138746, 1140747, 1142755, 1144769, 1146790, 1148818,
    1150853, 1152894, 1154943, 1156998, 1159060, 1161130, 1163206, 1165290,
    1167380, 1169478, 1171583, 1173695, 1175815, 1177941, 1180075, 1182217,
    1184366, 1186522, 1188686, 1190857, 1193036, 1195223, 1197417, 1199619,
    1201829, 1204046, 1206271, 1208504, 1210745, 1212995, 1215252, 1217517,
    1219790, 1222071, 1224360, 1226658, 1228964, 1231278, 1233601, 1235932,
    1238271, 1240619, 1242975, 1245340, 1247714, 1250096, 1252488, 1254887,
    1257296, 1259714, 1262140, 1264575, 1267020, 1269474, 1271936, 1274408,
    1276889, 1279380, 1281879, 1284388, 1286907, 1289435, 1291973, 1294520,
    1297077, 1299643, 1302220, 1304806, 1307402, 1310008, 1312624, 1315251,
    1317887, 1320533, 1323190, 1325857, 1328534, 1331222, 1333921, 1336629,
    1339349, 1342079, 1344820, 1347572, 1350334, 1353108, 1355892, 1358688,
    1361494, 1364312, 1367142, 1369982, 1372834, 1375697, 1378572, 1381459,
    1384357, 1387267, 1390189, 1393123, 1396069, 1399026, 1401996, 1404978,
    1407973, 1410980, 1413999, 1417031, 1420075, 1423132, 1426202, 1429284,
    1432380, 1435489, 1438610, 1441745, 1444893, 1448054, 1451229, 1454417,
    1457619, 1460835, 1464064, 1467307, 1470565, 1473836, 1477121, 1480421,
    1483735, 1487063, 1490406, 1493763, 1497135, 1500522, 1503924, 1507341,
    1510773, 1514220, 1517683, 1521161, 1524654, 1528163, 1531688, 1535228,
    1538785, 1542357, 1545946, 1549551, 1553172, 1556810, 1560465, 1564136,
    1567824, 1571529, 1575251, 1578990, 1582747, 1586521, 1590312, 1594122,
    1597949, 1601794, 1605657, 1609538, 1613438, 1617356, 1621292, 1625248,
    1629222, 1633215, 1637227, 1641259, 1645310, 1649380, 1653470, 1657580,
    1661711, 1665861, 1670031, 1674222, 1678433, 1682666, 1686919, 1691193,
    1695488, 1699805, 1704143, 1708503, 1712884, 1717288, 1721714, 1726162,
    1730633, 1735127, 1739643, 1744182, 1748745, 1753331, 1757941, 1762574,
    1767231, 1771913, 1776619, 1781349, 1786104, 1790884, 1795689, 1800519,
    1805375, 1810257, 1815165, 1820098, 1825058, 1830045, 1835058, 1840099,
    1845166, 1850261, 1855384, 1860534, 1865713, 1870920, 1876156, 1881420,
    1886713, 1892036, 1897388, 1902771, 1908183, 1913625, 1919098, 1924602,
    1930137, 1935703, 1941301, 1946931, 1952593, 1958287, 1964014, 1969774,
    1975567, 1981394, 1987255, 1993150, 1999080, 2005044, 2011043, 2017078,
    2023149, 2029255, 2035398, 2041577, 2047794, 2054048, 2060340, 2066669,
    2073037, 2079444, 2085890, 2092376, 2098901, 2105466, 2112072, 2118719,
    2125407, 2132137, 2138909, 2145724, 2152582, 2159482, 2166427, 2173416,
    2180449, 2187527, 2194651, 2201821, 2209037, 2216300, 2223610, 2230968,
    2238374, 2245828, 2253332, 2260885, 2268489, 2276143, 2283848, 2291605,
    2299415, 2307276, 2315192, 2323160, 2331184, 2339262, 2347396, 2355585,
    2363832, 2372135, 2380497, 2388917, 2397396, 2405934, 2414533, 2423193,
    2431914, 2440698, 2449545, 2458455, 2467430, 2476470, 2485575, 2494747,
    2503986, 2513293, 2522669, 2532114, 2541630, 2551216, 2560874, 2570605,
    2580410, 2590288, 2600242, 2610272, 2620379, 2630563, 2640827, 2651169,
    2661593, 2672098, 2682685, 2693356, 2704111, 2714951, 2725878, 2736893,
    2747996, 2759189, 2770472, 2781847, 2793316, 2804878, 2816536, 2828290,
    2840142, 2852092, 2864143, 2876295, 2888550, 2900909, 2913373, 2925944,
    2938624, 2951412, 2964312, 2977323, 2990449, 3003690, 3017048, 3030524,
    3044121, 3057839, 3071680, 3085646, 3099739, 3113960, 3128312, 3142795,
    3157413, 3172165, 3187056, 3202086, 3217257, 3232572, 3248033, 3263641,
    3279398, 3295308, 3311372, 3327592, 3343971, 3360511, 3377215, 3394084,
    3411122, 3428330, 3445712, 3463270, 3481007, 3498926, 3517029, 3535319,
    3553800, 3572473, 3591343, 3610412, 3629683, 3649161, 3668847, 3688746,
    3708861, 3729195, 3749752, 3770536, 3791551, 3812800, 3834288, 3856018,
    3877994, 3900221, 3922704, 3945445, 3968451, 3991726, 4015274, 4039100,
    4063210, 4087607, 4112299, 4137289, 4162584, 4188188, 4214109, 4240351,
    4266920, 4293823, 4321067, 4348657, 4376600, 4404903, 4433574, 4462619,
    4492045, 4521861, 4552074, 4582692, 4613724, 4645177, 4677060, 4709383,
    4742155, 4775384, 4809081, 4843255, 4877917, 4913077, 4948746, 4984936,
    5021657, 5058922, 5096742, 5135131, 5174101, 5213665, 5253837, 5294632,
    5336064, 5378147, 5420898, 5464333, 5508467, 5553319, 5598905, 5645244,
    5692355, 5740258, 5788971, 5838517, 5888916, 5940192, 5992366, 6045463,
    6099508, 6154526, 6210543, 6267588, 6325689, 6384875, 6445177, 6506627,
    6569258, 6633104, 6698202, 6764588, 6832301, 6901382, 6971872, 7043814,
    7117254, 7192240, 7268821, 7347048, 7426974, 7508657, 7592154, 7677526,
    7764838, 7854157, 7945551, 8039096, 8134867, 8232945, 8333414, 8436363,
    8541885, 8650078, 8761043, 8874891, 8991733, 9111690, 9234889, 9361462,
    9491549, 9625301, 9762872, 9904431, 10050152, 10200222, 10354838, 10514211,
    10678563, 10848131, 11023169, 11203944, 11390744, 11583875, 11783665, 11990463,
    12204646, 12426616, 12656807, 12895682, 13143743, 13401532, 13669630, 13948670,
    14239335, 14542367, 14858573, 15188831, 15534100, 15895426, 16273956, 16670950,
    17087791, 17526008, 17987286, 18473497, 18986718, 19529264, 20103722, 20712993,
    21360343, 22049454, 22784504, 23570245, 24412107, 25316328, 26290101, 27341773,
    28481082, 29719459, 31070412, 32550024, 34177594, 35976483, 37975245, 40209152,
    42722294, 45570516, 48825622, 52581509, 56963371, 62141929, 68356192, 75951396,
    85445391, 97651948, 113927345, 136712888, 170891185, 227854991, 341782571, 683565242,
    2147483647, -683565242, -341782571, -227854991, -170891185, -136712888, -113927345, -97651948,
    -85445391, -75951396, -68356192, -62141929, -56963371, -52581509, -48825622, -45570516,
    -42722294, -40209152, -37975245, -35976483, -34177594, -32550024, -31070412, -29719459,
    -28481082, -27341773, -26290101, -25316328, -24412107, -23570245, -22784504, -22049454,
    -21360343, -20712993, -20103722, -19529264, -18986718, -18473497, -17987286, -17526008,
    -17087791, -16670950, -16273956, -15895426, -15534100, -15188831, -14858573, -14542367,
    -14239335, -13948670, -13669630, -13401532, -13143743, -12895682, -12656807, -12426616,
    -12204646, -11990463, -11783665, -11583875, -11390744, -11203944, -11023169, -10848131,
    -10678563, -10514211, -10354838, -10200222, -10050152, -9904431, -9762872, -9625301,
    -9491549, -9361462, -9234889, -9111690, -8991733, -8874891, -8761043, -8650078,
    -8541885, -8436363, -8333414, -8232945, -8134867, -8039096, -7945551, -7854157,
    -7764838, -7677526, -7592154, -7508657, -7426974, -7347048, -7268821, -7192240,
    -7117254, -7043814, -6971872, -6901382, -6832301, -6764588, -6698202, -6633104,
    -6569258, -6506627, -6445177, -6384875, -6325689, -6267588, -6210543, -6154526,
    -6099508, -6045463, -5992366, -5940192, -5888916, -5838517, -5788971, -5740258,
    -5692355, -5645244, -5598905, -5553319, -5508467, -5464333, -5420898, -5378147,
    -5336064, -5294632, -5253837, -5213665, -5174101, -5135131, -5096742, -5058922,
    -5021657, -4984936, -4948746, -4913077, -4877917, -4843255, -4809081, -4775384,
    -4742155, -4709383, -4677060, -4645177, -4613724, -4582692, -4552074, -4521861,
    -4492045, -4462619, -4433574, -4404903, -4376600, -4348657, -4321067, -4293823,
    -4266920, -4240351, -4214109, -4188188, -4162584, -4137289, -4112299, -4087607,
    -4063210, -4039100, -4015274, -3991726, -3968451, -3945445, -3922704, -3900221,
    -3877994, -3856018, -3834288, -3812800, -3791551, -3770536, -3749752, -3729195,
    -3708861, -3688746, -3668847, -3649161, -3629683, -3610412, -3591343, -3572473,
    -3553800, -3535319, -3517029, -3498926, -3481007, -3463270, -3445712, -3428330,
    -3411122, -3394084, -3377215, -3360511, -3343971, -3327592, -3311372, -3295308,
    -3279398, -3263641, -3248033, -3232572, -3217257, -3202086, -3187056, -3172165,
    -3157413, -3142795, -3128312, -3113960, -3099739, -3085646, -3071680, -3057839,
    -3044121, -3030524, -3017048, -3003690, -2990449, -2977323, -2964312, -2951412,
    -2938624, -2925944, -2913373, -2900909, -2888550, -2876295, -2864143, -2852092,
    -2840142, -2828290, -2816536, -2804878, -2793316, -2781847, -2770472, -2759189,
    -2747996, -2736893, -2725878, -2714951, -2704111, -2693356, -2682685, -2672098,
    -2661593, -2651169, -2640827, -2630563, -2620379, -2610272, -2600242, -2590288,
    -2580410, -2570605, -2560874, -2551216, -2541630, -2532114, -2522669, -2513293,
    -2503986, -2494747, -2485575, -2476470, -2467430, -2458455, -2449545, -2440698,
    -2431914, -2423193, -2414533, -2405934, -2397396, -2388917, -2380497, -2372135,
    -2363832, -2355585, -2347396, -2339262, -2331184, -2323160, -2315192, -2307276,
    -2299415, -2291605, -2283848, -2276143, -2268489, -2260885, -2253332, -2245828,
    -2238374, -2230968, -2223610, -2216300, -2209037, -2201821, -2194651, -2187527,
    -2180449, -2173416, -2166427, -2159482, -2152582, -2145724, -2138909, -2132137,
    -2125407, -2118719, -2112072, -2105466, -2098901, -2092376, -2085890, -2079444,
    -2073037, -2066669, -2060340, -2054048, -2047794, -2041577, -2035398, -2029255,
    -2023149, -2017078, -2011043, -2005044, -1999080, -1993150, -1987255, -1981394,
    -1975567, -1969774, -1964014, -1958287, -1952593, -1946931, -1941301, -1935703,
    -1930137, -1924602, -1919098, -1913625, -1908183, -1902771, -1897388, -1892036,
    -1886713, -1881420, -1876156, -1870920, -1865713, -1860534, -1855384, -1850261,
    -1845166, -1840099, -1835058, -1830045, -1825058, -1820098, -1815165, -1810257,
    -1805375, -1800519, -1795689, -1790884, -1786104, -1781349, -1776619, -1771913,
    -1767231, -1762574, -1757941, -1753331, -1748745, -1744182, -1739643, -1735127,
    -1730633, -1726162, -1721714, -1717288, -1712884, -1708503, -1704143, -1699805,
    -1695488, -1691193, -1686919, -1682666, -1678433, -1674222, -1670031, -1665861,
    -1661711, -1657580, -1653470, -1649380, -1645310, -1641259, -1637227, -1633215,
    -1629222, -1625248, -1621292, -1617356, -1613438, -1609538, -1605657, -1601794,
    -1597949, -1594122, -1590312, -1586521, -1582747, -1578990, -1575251, -1571529,
    -1567824, -1564136, -1560465, -1556810, -1553172, -1549551, -1545946, -1542357,
    -1538785, -1535228, -1531688, -1528163, -1524654, -1521161, -1517683, -1514220,
    -1510773, -1507341, -1503924, -1500522, -1497135, -1493763, -1490406, -1487063,
    -1483735, -1480421, -1477121, -1473836, -1470565, -1467307, -1464064, -1460835,
    -1457619, -1454417, -1451229, -1448054, -1444893, -1441745, -1438610, -1435489,
    -1432380, -1429284, -1426202, -1423132, -1420075, -1417031, -1413999, -1410980,
    -1407973, -1404978, -1401996, -1399026, -1396069, -1393123, -1390189, -1387267,
    -1384357, -1381459, -1378572, -1375697, -1372834, -1369982, -1367142, -1364312,
    -1361494, -1358688, -1355892, -1353108, -1350334, -1347572, -1344820, -1342079,
    -1339349, -1336629, -1333921, -1331222, -1328534, -1325857, -1323190, -1320533,
    -1317887, -1315251, -1312624, -1310008, -1307402, -1304806, -1302220, -1299643,
    -1297077, -1294520, -1291973, -1289435, -1286907, -1284388, -1281879, -1279380,
    -1276889, -1274408, -1271936, -1269474, -1267020, -1264575, -1262140, -1259714,
    -1257296, -1254887, -1252488, -1250096, -1247714, -1245340, -1242975, -1240619,
    -1238271, -1235932, -1233601, -1231278, -1228964, -1226658, -1224360, -1222071,
    -1219790, -1217517, -1215252, -1212995, -1210745, -1208504, -1206271, -1204046,
    -1201829, -1199619, -1197417, -1195223, -1193036, -1190857, -1188686, -1186522,
    -1184366, -1182217, -1180075, -1177941, -1175815, -1173695, -1171583, -1169478,
    -1167380, -1165290, -1163206, -1161130, -1159060, -1156998, -1154943, -1152894,
    -1150853, -1148818, -1146790, -1144769, -1142755, -1140747, -1138746, -1136752,
    -1134764, -1132783, -1130809, -1128841, -1126880, -1124925, -1122976, -1121034,
    -1119098, -1117168, -1115245, -1113328, -1111418, -1109513, -1107615, -1105723,
    -1103836, -1101956, -1100083, -1098215, -1096353, -1094497, -1092647, -1090803,
    -1088964, -1087132, -1085305, -1083485, -1081670, -1079860, -1078057, -1076259,
    -1074466, -1072680, -1070899, -1069123, -1067353, -1065589, -1063830, -1062077,
    -1060329, -1058586, -1056849, -1055117, -1053391, -1051669, -1049954, -1048243,
    -1046538, -1044837, -1043142, -1041453, -1039768, -1038088, -1036414, -1034744,
    -1033080, -1031421, -1029766, -1028117, -1026473, -1024833, -1023199, -1021569,
    -1019944, -1018324, -1016709, -1015099, -1013493, -1011892, -1010296, -1008705,
    -1007118, -1005536, -1003959, -1002386, -1000818, -999254, -997695, -996141,
    -994591, -993046, -991505, -989968, -988436, -986909, -985385, -983866,
    -982352, -980842, -979336, -977835, -976338, -974845, -973356, -971872,
    -970391, -968915, -967444, -965976, -964512, -963053, -961598, -960146,
    -958699, -957256, -955817, -954382, -952951, -951524, -950101, -948682,
    -947267, -945855, -944448, -943045, -941645, -940249, -938857, -937469,
    -936085, -934704, -933328, -931955, -930585, -929220, -927858, -926500,
    -925145, -923794, -922447, -921104, -919764, -918428, -917095, -915766,
    -914440, -913118, -911799, -910484, -909173, -907865, -906560, -905259,
    -903962, -902667, -901377, -900089, -898805, -897524, -896247, -894973,
    -893702, -892435, -891171, -889910, -888653, -887399, -886148, -884900,
    -883656, -882415, -881176, -879942, -878710, -877481, -876256, -875034,
    -873815, -872599, -871386, -870176, -868969, -867766, -866565, -865367,
    -864173, -862981, -861793, -860607, -859425, -858245, -857069, -855895,
    -854724, -853556, -852392, -851230, -850070, -848914, -847761, -846610,
    -845463, -844318, -843176, -842037, -840900, -839767, -838636, -837508,
    -836383, -835260, -834140, -833023, -831909, -830797, -829688, -828582,
    -827479, -826378, -825279, -824184, -823091, -822001, -820913, -819828,
    -818745, -817665, -816588, -815513, -814441, -813372, -812305, -811240,
    -810178, -809118, -808061, -807007, -805955, -804905, -803858, -802814,
    -801771, -800732, -799694, -798660, -797627, -796597, -795569, -794544,
    -793521, -792501, -791483, -790467, -789453, -788442, -787433, -786427,
    -785423, -784421, -783421, -782424, -781429, -780437, -779446, -778458,
    -777472, -776488, -775507, -774528, -773551, -772576, -771603, -770633,
    -769665, -768698, -767735, -766773, -765813, -764856, -763901, -762947,
    -761996, -761048, -760101, -759156, -758213, -757273, -756335, -755398,
    -754464, -753532, -752602, -751673, -750747, -749823, -748901, -747981,
    -747063, -746147, -745233, -744321, -743411, -742503, -741597, -740693,
    -739791, -738891, -737992, -737096, -736202, -735309, -734419, -733530,
    -732643, -731759, -730876, -729995, -729115, -728238, -727363, -726489,
    -725617, -724748, -723880, -723013, -722149, -721286, -720426, -719567,
    -718710, -717854, -717001, -716149, -715299, -714451, -713605, -712760,
    -711917, -711076, -710237, -709399, -708563, -707729, -706897, -706066,
    -705237, -704410, -703584, -702760, -701938, -701118, -700299, -699482,
    -698666, -697853, -697040, -696230, -695421, -694614, -693808, -693004,
    -692202, -691401, -690602, -689805, -689009, -688215, -687422, -686631,
    -685842, -685054, -684268, -683483, -682700, -681918, -681138, -680360,
    -679583, -678807, -678034, -677261, -676490, -675721, -674953, -674187,
    -673423, -672659, -671898, -671137, -670379, -669621, -668866, -668111,
    -667359, -666607, -665857, -665109, -664362, -663617, -662872, -662130,
    -661389, -660649, -659911, -659174, -658438, -657704, -656972, -656240,
    -655510, -654782, -654055, -653329, -652605, -651882, -651161, -650440,
    -649722, -649004, -648288, -647574, -646860, -646148, -645438, -644728,
    -644020, -643314, -642608, -641904, -641202, -640500, -639800, -639102,
    -638404, -637708, -637013, -636320, -635628, -634937, -634247, -633559,
    -632872, -632186, -631501, -630818, -630136, -629455, -628776, -628097,
    -627420, -626744, -626070, -625397, -624724, -624054, -623384, -622716,
    -622048, -621382, -620718, -620054, -619392, -618730, -618070, -617412,
    -616754, -616098, -615442, -614788, -614135, -613484, -612833, -612184,
    -611536, -610889, -610243, -609598, -608954, -608312, -607671, -607030,
    -606391, -605754, -605117, -604481, -603847, -603213, -602581, -601950,
    -601320, -600691, -600063, -599436, -598811, -598186, -597563, -596940,
    -596319, -595699, -595080, -594462, -593845, -593229, -592614, -592000,
    -591387, -590776, -590165, -589556, -588947, -588340, -587733, -587128,
    -586524, -585920, -585318, -584717, -584117, -583518, -582919, -582322,
    -581726, -581131, -580537, -579944, -579352, -578761, -578171, -577582,
    -576994, -576407, -575821, -575235, -574651, -574068, -573486, -572905,
    -572325, -571745, -571167, -570590, -570014, -569438, -568864, -568290,
    -567718, -567146, -566576, -566006, -565437, -564869, -564303, -563737,
    -563172, -562608, -562045, -561482, -560921, -560361, -559801, -559243,
    -558685, -558128, -557573, -557018, -556464, -555911, -555359, -554807,
    -554257, -553707, -553159, -552611, -552064, -551518, -550973, -550429,
    -549886, -549343, -548802, -548261, -547721, -547182, -546644, -546107,
    -545570, -545035, -544500, -543966, -543433, -542901, -542370, -541840,
    -541310, -540781, -540253, -539726, -539200, -538674, -538150, -537626,
    -537103, -536581, -536060, -535539, -535019, -534501, -533982, -533465,
    -532949, -532433, -531918, -531404, -530891, -530378, -529867, -529356,
    -528846, -528337, -527828, -527320, -526813, -526307, -525802, -525297,
    -524794, -524291, -523788, -523287, -522786, -522286, -521787, -521288,
    -520791, -520294, -519798, -519302, -518807, -518314, -517820, -517328,
    -516836, -516345, -515855, -515366, -514877, -514389, -513902, -513415,
    -512929, -512444, -511960, -511476, -510994, -510511, -510030, -509549,
    -509069, -508590, -508111, -507634, -507156, -506680, -506204, -505729,
    -505255, -504781, -504308, -503836, -503364, -502894, -502423, -501954,
    -501485, -501017, -500550, -500083, -499617, -499152, -498687, -498223,
    -497760, -497297, -496835, -496374, -495913, -495453, -494994, -494535,
    -494077, -493620, -493163, -492707, -492252, -491797, -491343, -490890,
    -490437, -489985, -489533, -489083, -488632, -488183, -487734, -487286,
    -486838, -486391, -485945, -485499, -485054, -484610, -484166, -483723,
    -483281, -482839, -482397, -481957, -481517, -481077, -480638, -480200,
    -479763, -479326, -478889, -478454, -478019, -477584, -477150, -476717,
    -476284, -475852, -475421, -474990, -474559, -474130, -473701, -473272,
    -472844, -472417, -471990, -471564, -471139, -470714, -470289, -469865,
    -469442, -469020, -468597, -468176, -467755, -467335, -466915, -466496,
    -466077, -465659, -465242, -464825, -464409, -463993, -463578, -463163,
    -462749, -462335, -461922, -461510, -461098, -460687, -460276, -459866,
    -459456, -459047, -458639, -458231, -457823, -457416, -457010, -456604,
    -456199, -455794, -455390, -454986, -454583, -454181, -453779, -453377,
    -452976, -452576, -452176, -451777, -451378, -450979, -450582, -450184,
    -449788, -449391, -448996, -448600, -448206, -447812, -447418, -447025,
    -446632, -446240, -445849, -445457, -445067, -444677, -444287, -443898,
    -443510, -443122, -442734, -442347, -441961, -441575, -441189, -440804,
    -440419, -440035, -439652, -439269, -438886, -438504, -438123, -437741,
    -437361, -436981, -436601, -436222, -435843, -435465, -435087, -434710,
    -434333, -433957, -433581, -433206, -432831, -432457, -432083, -431710,
    -431337, -430964, -430592, -430221, -429850, -429479, -429109, -428739,
    -428370, -428001, -427633, -427265, -426898, -426531, -426164, -425798,
    -425433, -425068, -424703, -424339, -423975, -423612, -423249, -422887,
    -422525, -422163, -421802, -421442, -421082, -420722, -420363, -420004,
    -419645, -419287, -418930, -418573, -418216, -417860, -417504, -417149,
    -416794, -416440, -416086, -415732, -415379, -415026, -414674, -414322,
    -413971, -413620, -413269, -412919, -412569, -412220, -411871, -411522,
    -411174, -410827, -410479, -410133, -409786, -409440, -409095, -408749,
    -408405, -408060, -407716, -407373, -407030, -406687, -406345, -406003,
    -405662, -405320, -404980, -404640, -404300, -403960, -403621, -403283,
    -402944, -402606, -402269, -401932, -401595, -401259, -400923, -400588,
    -400253, -399918, -399583, -399250, -398916, -398583, -398250, -397918,
    -397586, -397254, -396923, -396592, -396262, -395932, -395602, -395273,
    -394944, -394615, -394287, -393959, -393632, -393305, -392978, -392652,
    -392326, -392001, -391676, -391351, -391026, -390702, -390379, -390055,
    -389732, -389410, -389088, -388766, -388444, -388123, -387803, -387482,
    -387162, -386843, -386523, -386205, -385886, -385568, -385250, -384932,
    -384615, -384299, -383982, -383666, -383350, -383035, -382720, -382405,
    -382091, -381777, -381464, -381150, -380838, -380525, -380213, -379901,
    -379590, -379278, -378968, -378657, -378347, -378037, -377728, -377419,
    -377110, -376802, -376493, -376186, -375878, -375571, -375265, -374958,
    -374652, -374346, -374041, -373736, -373431, -373127, -372823, -372519,
    -372216, -371913, -371610, -371308, -371006, -370704, -370403, -370101,
    -369801, -369500, -369200, -368900, -368601, -368302, -368003, -367705,
    -367406, -367109, -366811, -366514, -366217, -365920, -365624, -365328,
    -365033, -364737, -364442, -364148, -363853, -363559, -363265, -362972,
    -362679, -362386, -362094, -361801, -361509, -361218, -360927, -360636,
    -360345, -360055, -359765, -359475, -359186, -358896, -358608, -358319,
    -358031, -357743, -357455, -357168, -356881, -356594, -356308, -356022,
    -355736, -355451, -355165, -354880, -354596, -354311, -354027, -353744,
    -353460, -353177, -352894, -352612, -352329, -352047, -351766, -351484,
    -351203, -350922, -350642, -350362, -350082, -349802, -349523, -349243,
    -348965, -348686, -348408, -348130, -347852, -347575, -347298, -347021,
    -346744, -346468, -346192, -345916, -345641, -345366, -345091, -344816,
    -344542, -344268, -343994, -343720, -343447, -343174, -342902, -342629,
    -342357, -342085, -341814, -341542, -341271, -341000, -340730, -340460,
    -340190, -339920, -339651, -339381, -339113, -338844, -338576, -338307,
    -338040, -337772, -337505, -337238, -336971, -336704, -336438, -336172,
    -335906, -335641, -335376, -335111, -334846, -334582, -334318, -334054,
    -333790, -333527, -333264, -333001, -332738, -332476, -332214, -331952,
    -331690, -331429, -331168, -330907, -330646, -330386, -330126, -329866,
    -329606, -329347, -329088, -328829, -328570, -328312, -328054, -327796,
    -327539, -327281, -327024, -326767, -326511, -326254, -325998, -325742,
    -325487, -325231, -324976, -324721, -324467, -324212, -323958, -323704,
    -323450, -323197, -322944, -322691, -322438, -322185, -321933, -321681,
    -321429, -321178, -320926, -320675, -320424, -320174, -319923, -319673,
    -319423, -319174, -318924, -318675, -318426, -318177, -317929, -317681,
    -317432, -317185, -316937, -316690, -316443, -316196, -315949, -315703,
    -315456, -315210, -314965, -314719, -314474, -314229, -313984, -313739,
    -313495, -313250, -313006, -312763, -312519, -312276, -312033, -311790,
    -311547, -311305, -311063, -310821, -310579, -310337, -310096, -309855,
    -309614, -309374, -309133, -308893, -308653, -308413, -308173, -307934,
    -307695, -307456, -307217, -306979, -306741, -306503, -306265, -306027,
    -305790, -305552, -305315, -305079, -304842, -304606, -304369, -304133,
    -303898, -303662, -303427, -303192, -302957, -302722, -302488, -302253,
    -302019, -301785, -301552, -301318, -301085, -300852, -300619, -300387,
    -300154, -299922, -299690, -299458, -299226, -298995, -298764, -298533,
    -298302, -298071, -297841, -297611, -297381, -297151, -296921, -296692,
    -296463, -296234, -296005, -295776, -295548, -295320, -295092, -294864,
    -294636, -294409, -294182, -293955, -293728, -293501, -293275, -293048,
    -292822, -292596, -292371, -292145, -291920, -291695, -291470, -291245,
    -291021, -290796, -290572, -290348, -290124, -289901, -289678, -289454,
    -289231, -289009, -288786, -288563, -288341, -288119, -287897, -287676,
    -287454, -287233, -287012, -286791, -286570, -286349, -286129, -285909,
    -285689, -285469, -285249, -285030, -284810, -284591, -284372, -284154,
    -283935, -283717, -283499, -283281, -283063, -282845, -282628, -282410,
    -282193, -281976, -281759, -281543, -281326, -281110, -280894, -280678,
    -280463, -280247, -280032, -279817, -279602, -279387, -279172, -278958,
    -278743, -278529, -278315, -278102, -277888, -277675, -277461, -277248,
    -277035, -276823, -276610, -276398, -276186, -275974, -275762, -275550,
    -275338, -275127, -274916, -274705, -274494, -274283, -274073, -273863,
    -273652, -273442, -273233, -273023, -272813, -272604, -272395, -272186,
    -271977, -271768, -271560, -271352, -271143, -270935, -270728, -270520,
    -270312, -270105, -269898, -269691, -269484, -269277, -269071, -268864,
    -268658, -268452, -268246, -268041, -267835, -267630, -267424, -267219,
    -267014, -266810, -266605, -266401, -266196, -265992, -265788, -265585,
    -265381, -265177, -264974, -264771, -264568, -264365, -264162, -263960,
    -263757, -263555, -263353, -263151, -262949, -262748, -262546, -262345,
    -262144, -261943, -261742, -261542, -261341, -261141, -260940, -260740,
    -260540, -260341, -260141, -259942, -259742, -259543, -259344, -259145,
    -258947, -258748, -258550, -258351, -258153, -257955, -257758, -257560,
    -257362, -257165, -256968, -256771, -256574, -256377, -256180, -255984,
    -255788, -255592, -255396, -255200, -255004, -254808, -254613, -254418,
    -254222, -254027, -253833, -253638, -253443, -253249, -253055, -252860,
    -252666, -252473, -252279, -252085, -251892, -251699, -251505, -251312,
    -251120, -250927, -250734, -250542, -250350, -250157, -249965, -249774,
    -249582, -249390, -249199, -249007, -248816, -248625, -248434, -248244,
    -248053, -247863, -247672, -247482, -247292, -247102, -246912, -246723,
    -246533, -246344, -246154, -245965, -245776, -245588, -245399, -245210,
    -245022, -244834, -244645, -244457, -244270, -244082, -243894, -243707,
    -243519, -243332, -243145, -242958, -242771, -242585, -242398, -242212,
    -242025, -241839, -241653, -241467, -241281, -241096, -240910, -240725,
    -240540, -240355, -240170, -239985, -239800, -239615, -239431, -239247,
    -239062, -238878, -238694, -238511, -238327, -238143, -237960, -237777,
    -237593, -237410, -237227, -237045, -236862, -236679, -236497, -236315,
    -236133, -235951, -235769, -235587, -235405, -235224, -235042, -234861,
    -234680, -234499, -234318, -234137, -233956, -233776, -233595, -233415,
    -233235, -233055, -232875, -232695, -232516, -232336, -232157, -231977,
    -231798, -231619, -231440, -231261, -231082, -230904, -230725, -230547,
    -230369, -230191, -230013, -229835, -229657, -229479, -229302, -229125,
    -228947, -228770, -228593, -228416, -228239, -228063, -227886, -227710,
    -227533, -227357, -227181, -227005, -226829, -226653, -226478, -226302,
    -226127, -225952, -225777, -225601, -225427, -225252, -225077, -224902,
    -224728, -224554, -224379, -224205, -224031, -223857, -223684, -223510,
    -223336, -223163, -222990, -222816, -222643, -222470, -222297, -222125,
    -221952, -221779, -221607, -221435, -221262, -221090, -220918, -220747,
    -220575, -220403, -220232, -220060, -219889, -219718, -219546, -219376,
    -219205, -219034, -218863, -218693, -218522, -218352, -218182, -218012,
    -217842, -217672, -217502, -217332, -217163, -216993, -216824, -216654,
    -216485, -216316, -216147, -215979, -215810, -215641, -215473, -215304,
    -215136, -214968, -214800, -214632, -214464, -214296, -214128, -213961,
    -213793, -213626, -213459, -213292, -213125, -212958, -212791, -212624,
    -212458, -212291, -212125, -211958, -211792, -211626, -211460, -211294,
    -211128, -210963, -210797, -210632, -210466, -210301, -210136, -209971,
    -209806, -209641, -209476, -209311, -209147, -208982, -208818, -208654,
    -208490, -208326, -208162, -207998, -207834, -207670, -207507, -207343,
    -207180, -207017, -206853, -206690, -206527, -206364, -206202, -206039,
    -205876, -205714, -205551, -205389, -205227, -205065, -204903, -204741,
    -204579, -204417, -204256, -204094, -203933, -203772, -203610, -203449,
    -203288, -203127, -202966, -202806, -202645, -202484, -202324, -202164,
    -202003, -201843, -201683, -201523, -201363, -201203, -201044, -200884,
    -200725, -200565, -200406, -200247, -200087, -199928, -199769, -199611,
    -199452, -199293, -199135, -198976, -198818, -198659, -198501, -198343,
    -198185, -198027, -197869, -197711, -197554, -197396, -197239, -197081,
    -196924, -196767, -196610, -196453, -196296, -196139, -195982, -195825,
    -195669, -195512, -195356, -195199, -195043, -194887, -194731, -194575,
    -194419, -194263, -194108, -193952, -193797, -193641, -193486, -193331,
    -193175, -193020, -192865, -192710, -192556, -192401, -192246, -192092,
    -191937, -191783, -191629, -191474, -191320, -191166, -191012, -190858,
    -190705, -190551, -190397, -190244, -190090, -189937, -189784, -189631,
    -189477, -189324, -189172, -189019, -188866, -188713, -188561, -188408,
    -188256, -188103, -187951, -187799, -187647, -187495, -187343, -187191,
    -187039, -186888, -186736, -186585, -186433, -186282, -186131, -185979,
    -185828, -185677, -185526, -185376, -185225, -185074, -184924, -184773,
    -184623, -184472, -184322, -184172, -184022, -183872, -183722, -183572,
    -183422, -183272, -183123, -182973, -182824, -182674, -182525, -182376,
    -182227, -182078, -181929, -181780, -181631, -181482, -181333, -181185,
    -181036, -180888, -180739, -180591, -180443, -180295, -180147, -179999,
    -179851, -179703, -179555, -179408, -179260, -179113, -178965, -178818,
    -178671, -178523, -178376, -178229, -178082, -177935, -177789, -177642,
    -177495, -177349, -177202, -177056, -176909, -176763, -176617, -176471,
    -176325, -176179, -176033, -175887, -175741, -175596, -175450, -175304,
    -175159, -175014, -174868, -174723, -174578, -174433, -174288, -174143,
    -173998, -173853, -173709, -173564, -173419, -173275, -173130, -172986,
    -172842, -172698, -172554, -172409, -172266, -172122, -171978, -171834,
    -171690, -171547, -171403, -171260, -171116, -170973, -170830, -170686,
    -170543, -170400, -170257, -170114, -169972, -169829, -169686, -169544,
    -169401, -169259, -169116, -168974, -168832, -168689, -168547, -168405,
    -168263, -168121, -167979, -167838, -167696, -167554, -167413, -167271,
    -167130, -166988, -166847, -166706, -166565, -166424, -166283, -166142,
    -166001, -165860, -165719, -165579, -165438, -165297, -165157, -165017,
    -164876, -164736, -164596, -164456, -164316, -164176, -164036, -163896,
    -163756, -163616, -163477, -163337, -163198, -163058, -162919, -162779,
    -162640, -162501, -162362, -162223, -162084, -161945, -161806, -161667,
    -161528, -161390, -161251, -161113, -160974, -160836, -160697, -160559,
    -160421, -160283, -160145, -160007, -159869, -159731, -159593, -159455,
    -159318, -159180, -159042, -158905, -158767, -158630, -158493, -158355,
    -158218, -158081, -157944, -157807, -157670, -157533, -157396, -157260,
    -157123, -156986, -156850, -156713, -156577, -156441, -156304, -156168,
    -156032, -155896, -155760, -155624, -155488, -155352, -155216, -155080,
    -154945, -154809, -154674, -154538, -154403, -154267, -154132, -153997,
    -153861, -153726, -153591, -153456, -153321, -153186, -153052, -152917,
    -152782, -152647, -152513, -152378, -152244, -152109, -151975, -151841,
    -151707, -151572, -151438, -151304, -151170, -151036, -150902, -150769,
    -150635, -150501, -150368, -150234, -150100, -149967, -149834, -149700,
    -149567, -149434, -149301, -149167, -149034, -148901, -148768, -148636,
    -148503, -148370, -148237, -148105, -147972, -147839, -147707, -147575,
    -147442, -147310, -147178, -147045, -146913, -146781, -146649, -146517,
    -146385, -146254, -146122, -145990, -145858, -145727, -145595, -145464,
    -145332, -145201, -145069, -144938, -144807, -144676, -144545, -144414,
    -144282, -144152, -144021, -143890, -143759, -143628, -143498, -143367,
    -143236, -143106, -142975, -142845, -142715, -142584, -142454, -142324,
    -142194, -142064, -141934, -141804, -141674, -141544, -141414, -141284,
    -141155, -141025, -140895, -140766, -140636, -140507, -140377, -140248,
    -140119, -139990, -139860, -139731, -139602, -139473, -139344, -139215,
    -139087, -138958, -138829, -138700, -138572, -138443, -138315, -138186,
    -138058, -137929, -137801, -137673, -137544, -137416, -137288, -137160,
    -137032, -136904, -136776, -136648, -136520, -136393, -136265, -136137,
    -136010, -135882, -135754, -135627, -135500, -135372, -135245, -135118,
    -134990, -134863, -134736, -134609, -134482, -134355, -134228, -134101,
    -133975, -133848, -133721, -133594, -133468, -133341, -133215, -133088,
    -132962, -132835, -132709, -132583, -132457, -132330, -132204, -132078,
    -131952, -131826, -131700, -131574, -131449, -131323, -131197, -131071,
    -130946, -130820, -130695, -130569, -130444, -130318, -130193, -130068,
    -129942, -129817, -129692, -129567, -129442, -129317, -129192, -129067,
    -128942, -128817, -128692, -128568, -128443, -128318, -128194, -128069,
    -127945, -127820, -127696, -127571, -127447, -127323, -127199, -127074,
    -126950, -126826, -126702, -126578, -126454, -126330, -126207, -126083,
    -125959, -125835, -125712, -125588, -125464, -125341, -125217, -125094,
    -124970, -124847, -124724, -124601, -124477, -124354, -124231, -124108,
    -123985, -123862, -123739, -123616, -123493, -123370, -123248, -123125,
    -123002, -122880, -122757, -122634, -122512, -122389, -122267, -122145,
    -122022, -121900, -121778, -121655, -121533, -121411, -121289, -121167,
    -121045, -120923, -120801, -120679, -120558, -120436, -120314, -120192,
    -120071, -119949, -119828, -119706, -119585, -119463, -119342, -119220,
    -119099, -118978, -118857, -118736, -118614, -118493, -118372, -118251,
    -118130, -118009, -117888, -117768, -117647, -117526, -117405, -117285,
    -117164, -117043, -116923, -116802, -116682, -116561, -116441, -116321,
    -116200, -116080, -115960, -115840, -115720, -115600, -115479, -115359,
    -115239, -115120, -115000, -114880, -114760, -114640, -114520, -114401,
    -114281, -114161, -114042, -113922, -113803, -113683, -113564, -113445,
    -113325, -113206, -113087, -112967, -112848, -112729, -112610, -112491,
    -112372, -112253, -112134, -112015, -111896, -111777, -111659, -111540,
    -111421, -111303, -111184, -111065, -110947, -110828, -110710, -110591,
    -110473, -110355, -110236, -110118, -110000, -109881, -109763, -109645,
    -109527, -109409, -109291, -109173, -109055, -108937, -108819, -108701,
    -108584, -108466, -108348, -108230, -108113, -107995, -107878, -107760,
    -107643, -107525, -107408, -107290, -107173, -107056, -106938, -106821,
    -106704, -106587, -106470, -106352, -106235, -106118, -106001, -105884,
    -105768, -105651, -105534, -105417, -105300, -105184, -105067, -104950,
    -104834, -104717, -104600, -104484, -104367, -104251, -104135, -104018,
    -103902, -103786, -103669, -103553, -103437, -103321, -103204, -103088,
    -102972, -102856, -102740, -102624, -102508, -102393, -102277, -102161,
    -102045, -101929, -101814, -101698, -101582, -101467, -101351, -101236,
    -101120, -101005, -100889, -100774, -100658, -100543, -100428, -100313,
    -100197, -100082, -99967, -99852, -99737, -99622, -99507, -99392,
    -99277, -99162, -99047, -98932, -98817, -98702, -98588, -98473,
    -98358, -98243, -98129, -98014, -97900, -97785, -97671, -97556,
    -97442, -97327, -97213, -97099, -96984, -96870, -96756, -96642,
    -96527, -96413, -96299, -96185, -96071, -95957, -95843, -95729,
    -95615, -95501, -95387, -95273, -95160, -95046, -94932, -94819,
    -94705, -94591, -94478, -94364, -94250, -94137, -94023, -93910,
    -93797, -93683, -93570, -93457, -93343, -93230, -93117, -93004,
    -92890, -92777, -92664, -92551, -92438, -92325, -92212, -92099,
    -91986, -91873, -91760, -91648, -91535, -91422, -91309, -91197,
    -91084, -90971, -90859, -90746, -90633, -90521, -90408, -90296,
    -90183, -90071, -89959, -89846, -89734, -89622, -89509, -89397,
    -89285, -89173, -89061, -88949, -88836, -88724, -88612, -88500,
    -88388, -88276, -88165, -88053, -87941, -87829, -87717, -87605,
    -87494, -87382, -87270, -87159, -87047, -86935, -86824, -86712,
    -86601, -86489, -86378, -86266, -86155, -86044, -85932, -85821,
    -85710, -85598, -85487, -85376, -85265, -85154, -85042, -84931,
    -84820, -84709, -84598, -84487, -84376, -84265, -84154, -84044,
    -83933, -83822, -83711, -83600, -83490, -83379, -83268, -83157,
    -83047, -82936, -82826, -82715, -82605, -82494, -82384, -82273,
    -82163, -82052, -81942, -81832, -81721, -81611, -81501, -81391,
    -81280, -81170, -81060, -80950, -80840, -80730, -80620, -80510,
    -80400, -80290, -80180, -80070, -79960, -79850, -79740, -79630,
    -79521, -79411, -79301, -79191, -79082, -78972, -78862, -78753,
    -78643, -78534, -78424, -78314, -78205, -78095, -77986, -77877,
    -77767, -77658, -77549, -77439, -77330, -77221, -77111, -77002,
    -76893, -76784, -76675, -76566, -76456, -76347, -76238, -76129,
    -76020, -75911, -75802, -75694, -75585, -75476, -75367, -75258,
    -75149, -75040, -74932, -74823, -74714, -74606, -74497, -74388,
    -74280, -74171, -74063, -73954, -73845, -73737, -73628, -73520,
    -73412, -73303, -73195, -73086, -72978, -72870, -72762, -72653,
    -72545, -72437, -72329, -72220, -72112, -72004, -71896, -71788,
    -71680, -71572, -71464, -71356, -71248, -71140, -71032, -70924,
    -70816, -70708, -70601, -70493, -70385, -70277, -70169, -70062,
    -69954, -69846, -69739, -69631, -69523, -69416, -69308, -69201,
    -69093, -68986, -68878, -68771, -68663, -68556, -68449, -68341,
    -68234, -68126, -68019, -67912, -67805, -67697, -67590, -67483,
    -67376, -67269, -67161, -67054, -66947, -66840, -66733, -66626,
    -66519, -66412, -66305, -66198, -66091, -65984, -65877, -65771,
    -65664, -65557, -65450, -65343, -65236, -65130, -65023, -64916,
    -64810, -64703, -64596, -64490, -64383, -64276, -64170, -64063,
    -63957, -63850, -63744, -63637, -63531, -63425, -63318, -63212,
    -63105, -62999, -62893, -62786, -62680, -62574, -62468, -62361,
    -62255, -62149, -62043, -61937, -61830, -61724, -61618, -61512,
    -61406, -61300, -61194, -61088, -60982, -60876, -60770, -60664,
    -60558, -60452, -60347, -60241, -60135, -60029, -59923, -59818,
    -59712, -59606, -59500, -59395, -59289, -59183, -59078, -58972,
    -58866, -58761, -58655, -58550, -58444, -58339, -58233, -58128,
    -58022, -57917, -57811, -57706, -57600, -57495, -57390, -57284,
    -57179, -57074, -56969, -56863, -56758, -56653, -56548, -56442,
    -56337, -56232, -56127, -56022, -55917, -55811, -55706, -55601,
    -55496, -55391, -55286, -55181, -55076, -54971, -54866, -54761,
    -54657, -54552, -54447, -54342, -54237, -54132, -54027, -53923,
    -53818, -53713, -53608, -53504, -53399, -53294, -53190, -53085,
    -52980, -52876, -52771, -52666, -52562, -52457, -52353, -52248,
    -52144, -52039, -51935, -51830, -51726, -51621, -51517, -51413,
    -51308, -51204, -51099, -50995, -50891, -50786, -50682, -50578,
    -50474, -50369, -50265, -50161, -50057, -49952, -49848, -49744,
    -49640, -49536, -49432, -49328, -49224, -49119, -49015, -48911,
    -48807, -48703, -48599, -48495, -48391, -48287, -48184, -48080,
    -47976, -47872, -47768, -47664, -47560, -47456, -47353, -47249,
    -47145, -47041, -46937, -46834, -46730, -46626, -46523, -46419,
    -46315, -46212, -46108, -46004, -45901, -45797, -45693, -45590,
    -45486, -45383, -45279, -45176, -45072, -44969, -44865, -44762,
    -44658, -44555, -44451, -44348, -44245, -44141, -44038, -43934,
    -43831, -43728, -43624, -43521, -43418, -43315, -43211, -43108,
    -43005, -42902, -42798, -42695, -42592, -42489, -42386, -42282,
    -42179, -42076, -41973, -41870, -41767, -41664, -41561, -41458,
    -41355, -41252, -41149, -41046, -40943, -40840, -40737, -40634,
    -40531, -40428, -40325, -40222, -40119, -40016, -39913, -39811,
    -39708, -39605, -39502, -39399, -39296, -39194, -39091, -38988,
    -38885, -38783, -38680, -38577, -38475, -38372, -38269, -38166,
    -38064, -37961, -37859, -37756, -37653, -37551, -37448, -37346,
    -37243, -37140, -37038, -36935, -36833, -36730, -36628, -36525,
    -36423, -36320, -36218, -36115, -36013, -35911, -35808, -35706,
    -35603, -35501, -35399, -35296, -35194, -35092, -34989, -34887,
    -34785, -34682, -34580, -34478, -34376, -34273, -34171, -34069,
    -33967, -33864, -33762, -33660, -33558, -33456, -33353, -33251,
    -33149, -33047, -32945, -32843, -32741, -32639, -32537, -32434,
    -32332, -32230, -32128, -32026, -31924, -31822, -31720, -31618,
    -31516, -31414, -31312, -31210, -31108, -31006, -30904, -30803,
    -30701, -30599, -30497, -30395, -30293, -30191, -30089, -29987,
    -29886, -29784, -29682, -29580, -29478, -29377, -29275, -29173,
    -29071, -28969, -28868, -28766, -28664, -28562, -28461, -28359,
    -28257, -28156, -28054, -27952, -27851, -27749, -27647, -27546,
    -27444, -27342, -27241, -27139, -27038, -26936, -26834, -26733,
    -26631, -26530, -26428, -26327, -26225, -26123, -26022, -25920,
    -25819, -25717, -25616, -25514, -25413, -25311, -25210, -25109,
    -25007, -24906, -24804, -24703, -24601, -24500, -24399, -24297,
    -24196, -24094, -23993, -23892, -23790, -23689, -23588, -23486,
    -23385, -23284, -23182, -23081, -22980, -22878, -22777, -22676,
    -22574, -22473, -22372, -22271, -22169, -22068, -21967, -21866,
    -21764, -21663, -21562, -21461, -21360, -21258, -21157, -21056,
    -20955, -20854, -20753, -20651, -20550, -20449, -20348, -20247,
    -20146, -20045, -19943, -19842, -19741, -19640, -19539, -19438,
    -19337, -19236, -19135, -19034, -18933, -18832, -18731, -18629,
    -18528, -18427, -18326, -18225, -18124, -18023, -17922, -17821,
    -17720, -17619, -17518, -17417, -17316, -17215, -17115, -17014,
    -16913, -16812, -16711, -16610, -16509, -16408, -16307, -16206,
    -16105, -16004, -15903, -15802, -15702, -15601, -15500, -15399,
    -15298, -15197, -15096, -14995, -14895, -14794, -14693, -14592,
    -14491, -14390, -14290, -14189, -14088, -13987, -13886, -13785,
    -13685, -13584, -13483, -13382, -13281, -13181, -13080, -12979,
    -12878, -12778, -12677, -12576, -12475, -12374, -12274, -12173,
    -12072, -11971, -11871, -11770, -11669, -11569, -11468, -11367,
    -11266, -11166, -11065, -10964, -10864, -10763, -10662, -10561,
    -10461, -10360, -10259, -10159, -10058, -9957, -9857, -9756,
    -9655, -9555, -9454, -9353, -9253, -9152, -9051, -8951,
    -8850, -8749, -8649, -8548, -8448, -8347, -8246, -8146,
    -8045, -7944, -7844, -7743, -7643, -7542, -7441, -7341,
    -7240, -7139, -7039, -6938, -6838, -6737, -6636, -6536,
    -6435, -6335, -6234, -6134, -6033, -5932, -5832, -5731,
    -5631, -5530, -5429, -5329, -5228, -5128, -5027, -4927,
    -4826, -4725, -4625, -4524, -4424, -4323, -4223, -4122,
    -4022, -3921, -3820, -3720, -3619, -3519, -3418, -3318,
    -3217, -3117, -3016, -2916, -2815, -2714, -2614, -2513,
    -2413, -2312, -2212, -2111, -2011, -1910, -1810, -1709,
    -1609, -1508, -1407, -1307, -1206, -1106, -1005, -905,
    -804, -704, -603, -503, -402, -302, -201, -101,
    0, 101, 201, 302, 402, 503, 603, 704,
    804, 905, 1005, 1106, 1206, 1307, 1407, 1508,
    1609, 1709, 1810, 1910, 2011, 2111, 2212, 2312,
    2413, 2513, 2614, 2714, 2815, 2916, 3016, 3117,
    3217, 3318, 3418, 3519, 3619, 3720, 3820, 3921,
    4022, 4122, 4223, 4323, 4424, 4524, 4625, 4725,
    4826, 4927, 5027, 5128, 5228, 5329, 5429, 5530,
    5631, 5731, 5832, 5932, 6033, 6134, 6234, 6335,
    6435, 6536, 6636, 6737, 6838, 6938, 7039, 7139,
    7240, 7341, 7441, 7542, 7643, 7743, 7844, 7944,
    8045, 8146, 8246, 8347, 8448, 8548, 8649, 8749,
    8850, 8951, 9051, 9152, 9253, 9353, 9454, 9555,
    9655, 9756, 9857, 9957, 10058, 10159, 10259, 10360,
    10461, 10561, 10662, 10763, 10864, 10964, 11065, 11166,
    11266, 11367, 11468, 11569, 11669, 11770, 11871, 11971,
    12072, 12173, 12274, 12374, 12475, 12576, 12677, 12778,
    12878, 12979, 13080, 13181, 13281, 13382, 13483, 13584,
    13685, 13785, 13886, 13987, 14088, 14189, 14290, 14390,
    14491, 14592, 14693, 14794, 14895, 14995, 15096, 15197,
    15298, 15399, 15500, 15601, 15702, 15802, 15903, 16004,
    16105, 16206, 16307, 16408, 16509, 16610, 16711, 16812,
    16913, 17014, 17115, 17215, 17316, 17417, 17518, 17619,
    17720, 17821, 17922, 18023, 18124, 18225, 18326, 18427,
    18528, 18629, 18731, 18832, 18933, 19034, 19135, 19236,
    19337, 19438, 19539, 19640, 19741, 19842, 19943, 20045,
    20146, 20247, 20348, 20449, 20550, 20651, 20753, 20854,
    20955, 21056, 21157, 21258, 21360, 21461, 21562, 21663,
    21764, 21866, 21967, 22068, 22169, 22271, 22372, 22473,
    22574, 22676, 22777, 22878, 22980, 23081, 23182, 23284,
    23385, 23486, 23588, 23689, 23790, 23892, 23993, 24094,
    24196, 24297, 24399, 24500, 24601, 24703, 24804, 24906,
    25007, 25109, 25210, 25311, 25413, 25514, 25616, 25717,
    25819, 25920, 26022, 26123, 26225, 26327, 26428, 26530,
    26631, 26733, 26834, 26936, 27038, 27139, 27241, 27342,
    27444, 27546, 27647, 27749, 27851, 27952, 28054, 28156,
    28257, 28359, 28461, 28562, 28664, 28766, 28868, 28969,
    29071, 29173, 29275, 29377, 29478, 29580, 29682, 29784,
    29886, 29987, 30089, 30191, 30293, 30395, 30497, 30599,
    30701, 30803, 30904, 31006, 31108, 31210, 31312, 31414,
    31516, 31618, 31720, 31822, 31924, 32026, 32128, 32230,
    32332, 32434, 32537, 32639, 32741, 32843, 32945, 33047,
    33149, 33251, 33353, 33456, 33558, 33660, 33762, 33864,
    33967, 34069, 34171, 34273, 34376, 34478, 34580, 34682,
    34785, 34887, 34989, 35092, 35194, 35296, 35399, 35501,
    35603, 35706, 35808, 35911, 36013, 36115, 36218, 36320,
    36423, 36525, 36628, 36730, 36833, 36935, 37038, 37140,
    37243, 37346, 37448, 37551, 37653, 37756, 37859, 37961,
    38064, 38166, 38269, 38372, 38475, 38577, 38680, 38783,
    38885, 38988, 39091, 39194, 39296, 39399, 39502, 39605,
    39708, 39811, 39913, 40016, 40119, 40222, 40325, 40428,
    40531, 40634, 40737, 40840, 40943, 41046, 41149, 41252,
    41355, 41458, 41561, 41664, 41767, 41870, 41973, 42076,
    42179, 42282, 42386, 42489, 42592, 42695, 42798, 42902,
    43005, 43108, 43211, 43315, 43418, 43521, 43624, 43728,
    43831, 43934, 44038, 44141, 44245, 44348, 44451, 44555,
    44658, 44762, 44865, 44969, 45072, 45176, 45279, 45383,
    45486, 45590, 45693, 45797, 45901, 46004, 46108, 46212,
    46315, 46419, 46523, 46626, 46730, 46834, 46937, 47041,
    47145, 47249, 47353, 47456, 47560, 47664, 47768, 47872,
    47976, 48080, 48184, 48287, 48391, 48495, 48599, 48703,
    48807, 48911, 49015, 49119, 49224, 49328, 49432, 49536,
    49640, 49744, 49848, 49952, 50057, 50161, 50265, 50369,
    50474, 50578, 50682, 50786, 50891, 50995, 51099, 51204,
    51308, 51413, 51517, 51621, 51726, 51830, 51935, 52039,
    52144, 52248, 52353, 52457, 52562, 52666, 52771, 52876,
    52980, 53085, 53190, 53294, 53399, 53504, 53608, 53713,
    53818, 53923, 54027, 54132, 54237, 54342, 54447, 54552,
    54657, 54761, 54866, 54971, 55076, 55181, 55286, 55391,
    55496, 55601, 55706, 55811, 55917, 56022, 56127, 56232,
    56337, 56442, 56548, 56653, 56758, 56863, 56969, 57074,
    57179, 57284, 57390, 57495, 57600, 57706, 57811, 57917,
    58022, 58128, 58233, 58339, 58444, 58550, 58655, 58761,
    58866, 58972, 59078, 59183, 59289, 59395, 59500, 59606,
    59712, 59818, 59923, 60029, 60135, 60241, 60347, 60452,
    60558, 60664, 60770, 60876, 60982, 61088, 61194, 61300,
    61406, 61512, 61618, 61724, 61830, 61937, 62043, 62149,
    62255, 62361, 62468, 62574, 62680, 62786, 62893, 62999,
    63105, 63212, 63318, 63425, 63531, 63637, 63744, 63850,
    63957, 64063, 64170, 64276, 64383, 64490, 64596, 64703,
    64810, 64916, 65023, 65130, 65236, 65343, 65450, 65557,
    65664, 65771, 65877, 65984, 66091, 66198, 66305, 66412,
    66519, 66626, 66733, 66840, 66947, 67054, 67161, 67269,
    67376, 67483, 67590, 67697, 67805, 67912, 68019, 68126,
    68234, 68341, 68449, 68556, 68663, 68771, 68878, 68986,
    69093, 69201, 69308, 69416, 69523, 69631, 69739, 69846,
    69954, 70062, 70169, 70277, 70385, 70493, 70601, 70708,
    70816, 70924, 71032, 71140, 71248, 71356, 71464, 71572,
    71680, 71788, 71896, 72004, 72112, 72220, 72329, 72437,
    72545, 72653, 72762, 72870, 72978, 73086, 73195, 73303,
    73412, 73520, 73628, 73737, 73845, 73954, 74063, 74171,
    74280, 74388, 74497, 74606, 74714, 74823, 74932, 75040,
    75149, 75258, 75367, 75476, 75585, 75694, 75802, 75911,
    76020, 76129, 76238, 76347, 76456, 76566, 76675, 76784,
    76893, 77002, 77111, 77221, 77330, 77439, 77549, 77658,
    77767, 77877, 77986, 78095, 78205, 78314, 78424, 78534,
    78643, 78753, 78862, 78972, 79082, 79191, 79301, 79411,
    79521, 79630, 79740, 79850, 79960, 80070, 80180, 80290,
    80400, 80510, 80620, 80730, 80840, 80950, 81060, 81170,
    81280, 81391, 81501, 81611, 81721, 81832, 81942, 82052,
    82163, 82273, 82384, 82494, 82605, 82715, 82826, 82936,
    83047, 83157, 83268, 83379, 83490, 83600, 83711, 83822,
    83933, 84044, 84154, 84265, 84376, 84487, 84598, 84709,
    84820, 84931, 85042, 85154, 85265, 85376, 85487, 85598,
    85710, 85821, 85932, 86044, 86155, 86266, 86378, 86489,
    86601, 86712, 86824, 86935, 87047, 87159, 87270, 87382,
    87494, 87605, 87717, 87829, 87941, 88053, 88165, 88276,
    88388, 88500, 88612, 88724, 88836, 88949, 89061, 89173,
    89285, 89397, 89509, 89622, 89734, 89846, 89959, 90071,
    90183, 90296, 90408, 90521, 90633, 90746, 90859, 90971,
    91084, 91197, 91309, 91422, 91535, 91648, 91760, 91873,
    91986, 92099, 92212, 92325, 92438, 92551, 92664, 92777,
    92890, 93004, 93117, 93230, 93343, 93457, 93570, 93683,
    93797, 93910, 94023, 94137, 94250, 94364, 94478, 94591,
    94705, 94819, 94932, 95046, 95160, 95273, 95387, 95501,
    95615, 95729, 95843, 95957, 96071, 96185, 96299, 96413,
    96527, 96642, 96756, 96870, 96984, 97099, 97213, 97327,
    97442, 97556, 97671, 97785, 97900, 98014, 98129, 98243,
    98358, 98473, 98588, 98702, 98817, 98932, 99047, 99162,
    99277, 99392, 99507, 99622, 99737, 99852, 99967, 100082,
    100197, 100313, 100428, 100543, 100658, 100774, 100889, 101005,
    101120, 101236, 101351, 101467, 101582, 101698, 101814, 101929,
    102045, 102161, 102277, 102393, 102508, 102624, 102740, 102856,
    102972, 103088, 103204, 103321, 103437, 103553, 103669, 103786,
    103902, 104018, 104135, 104251, 104367, 104484, 104600, 104717,
    104834, 104950, 105067, 105184, 105300, 105417, 105534, 105651,
    105768, 105884, 106001, 106118, 106235, 106352, 106470, 106587,
    106704, 106821, 106938, 107056, 107173, 107290, 107408, 107525,
    107643, 107760, 107878, 107995, 108113, 108230, 108348, 108466,
    108584, 108701, 108819, 108937, 109055, 109173, 109291, 109409,
    109527, 109645, 109763, 109881, 110000, 110118, 110236, 110355,
    110473, 110591, 110710, 110828, 110947, 111065, 111184, 111303,
    111421, 111540, 111659, 111777, 111896, 112015, 112134, 112253,
    112372, 112491, 112610, 112729, 112848, 112967, 113087, 113206,
    113325, 113445, 113564, 113683, 113803, 113922, 114042, 114161,
    114281, 114401, 114520, 114640, 114760, 114880, 115000, 115120,
    115239, 115359, 115479, 115600, 115720, 115840, 115960, 116080,
    116200, 116321, 116441, 116561, 116682, 116802, 116923, 117043,
    117164, 117285, 117405, 117526, 117647, 117768, 117888, 118009,
    118130, 118251, 118372, 118493, 118614, 118736, 118857, 118978,
    119099, 119220, 119342, 119463, 119585, 119706, 119828, 119949,
    120071, 120192, 120314, 120436, 120558, 120679, 120801, 120923,
    121045, 121167, 121289, 121411, 121533, 121655, 121778, 121900,
    122022, 122145, 122267, 122389, 122512, 122634, 122757, 122880,
    123002, 123125, 123248, 123370, 123493, 123616, 123739, 123862,
    123985, 124108, 124231, 124354, 124477, 124601, 124724, 124847,
    124970, 125094, 125217, 125341, 125464, 125588, 125712, 125835,
    125959, 126083, 126207, 126330, 126454, 126578, 126702, 126826,
    126950, 127074, 127199, 127323, 127447, 127571, 127696, 127820,
    127945, 128069, 128194, 128318, 128443, 128568, 128692, 128817,
    128942, 129067, 129192, 129317, 129442, 129567, 129692, 129817,
    129942, 130068, 130193, 130318, 130444, 130569, 130695, 130820,
    130946, 131071, 131197, 131323, 131449, 131574, 131700, 131826,
    131952, 132078, 132204, 132330, 132457, 132583, 132709, 132835,
    132962, 133088, 133215, 133341, 133468, 133594, 133721, 133848,
    133975, 134101, 134228, 134355, 134482, 134609, 134736, 134863,
    134990, 135118, 135245, 135372, 135500, 135627, 135754, 135882,
    136010, 136137, 136265, 136393, 136520, 136648, 136776, 136904,
    137032, 137160, 137288, 137416, 137544, 137673, 137801, 137929,
    138058, 138186, 138315, 138443, 138572, 138700, 138829, 138958,
    139087, 139215, 139344, 139473, 139602, 139731, 139860, 139990,
    140119, 140248, 140377, 140507, 140636, 140766, 140895, 141025,
    141155, 141284, 141414, 141544, 141674, 141804, 141934, 142064,
    142194, 142324, 142454, 142584, 142715, 142845, 142975, 143106,
    143236, 143367, 143498, 143628, 143759, 143890, 144021, 144152,
    144282, 144414, 144545, 144676, 144807, 144938, 145069, 145201,
    145332, 145464, 145595, 145727, 145858, 145990, 146122, 146254,
    146385, 146517, 146649, 146781, 146913, 147045, 147178, 147310,
    147442, 147575, 147707, 147839, 147972, 148105, 148237, 148370,
    148503, 148636, 148768, 148901, 149034, 149167, 149301, 149434,
    149567, 149700, 149834, 149967, 150100, 150234, 150368, 150501,
    150635, 150769, 150902, 151036, 151170, 151304, 151438, 151572,
    151707, 151841, 151975, 152109, 152244, 152378, 152513, 152647,
    152782, 152917, 153052, 153186, 153321, 153456, 153591, 153726,
    153861, 153997, 154132, 154267, 154403, 154538, 154674, 154809,
    154945, 155080, 155216, 155352, 155488, 155624, 155760, 155896,
    156032, 156168, 156304, 156441, 156577, 156713, 156850, 156986,
    157123, 157260, 157396, 157533, 157670, 157807, 157944, 158081,
    158218, 158355, 158493, 158630, 158767, 158905, 159042, 159180,
    159318, 159455, 159593, 159731, 159869, 160007, 160145, 160283,
    160421, 160559, 160697, 160836, 160974, 161113, 161251, 161390,
    161528, 161667, 161806, 161945, 162084, 162223, 162362, 162501,
    162640, 162779, 162919, 163058, 163198, 163337, 163477, 163616,
    163756, 163896, 164036, 164176, 164316, 164456, 164596, 164736,
    164876, 165017, 165157, 165297, 165438, 165579, 165719, 165860,
    166001, 166142, 166283, 166424, 166565, 166706, 166847, 166988,
    167130, 167271, 167413, 167554, 167696, 167838, 167979, 168121,
    168263, 168405, 168547, 168689, 168832, 168974, 169116, 169259,
    169401, 169544, 169686, 169829, 169972, 170114, 170257, 170400,
    170543, 170686, 170830, 170973, 171116, 171260, 171403, 171547,
    171690, 171834, 171978, 172122, 172266, 172409, 172554, 172698,
    172842, 172986, 173130, 173275, 173419, 173564, 173709, 173853,
    173998, 174143, 174288, 174433, 174578, 174723, 174868, 175014,
    175159, 175304, 175450, 175596, 175741, 175887, 176033, 176179,
    176325, 176471, 176617, 176763, 176909, 177056, 177202, 177349,
    177495, 177642, 177789, 177935, 178082, 178229, 178376, 178523,
    178671, 178818, 178965, 179113, 179260, 179408, 179555, 179703,
    179851, 179999, 180147, 180295, 180443, 180591, 180739, 180888,
    181036, 181185, 181333, 181482, 181631, 181780, 181929, 182078,
    182227, 182376, 182525, 182674, 182824, 182973, 183123, 183272,
    183422, 183572, 183722, 183872, 184022, 184172, 184322, 184472,
    184623, 184773, 184924, 185074, 185225, 185376, 185526, 185677,
    185828, 185979, 186131, 186282, 186433, 186585, 186736, 186888,
    187039, 187191, 187343, 187495, 187647, 187799, 187951, 188103,
    188256, 188408, 188561, 188713, 188866, 189019, 189172, 189324,
    189477, 189631, 189784, 189937, 190090, 190244, 190397, 190551,
    190705, 190858, 191012, 191166, 191320, 191474, 191629, 191783,
    191937, 192092, 192246, 192401, 192556, 192710, 192865, 193020,
    193175, 193331, 193486, 193641, 193797, 193952, 194108, 194263,
    194419, 194575, 194731, 194887, 195043, 195199, 195356, 195512,
    195669, 195825, 195982, 196139, 196296, 196453, 196610, 196767,
    196924, 197081, 197239, 197396, 197554, 197711, 197869, 198027,
    198185, 198343, 198501, 198659, 198818, 198976, 199135, 199293,
    199452, 199611, 199769, 199928, 200087, 200247, 200406, 200565,
    200725, 200884, 201044, 201203, 201363, 201523, 201683, 201843,
    202003, 202164, 202324, 202484, 202645, 202806, 202966, 203127,
    203288, 203449, 203610, 203772, 203933, 204094, 204256, 204417,
    204579, 204741, 204903, 205065, 205227, 205389, 205551, 205714,
    205876, 206039, 206202, 206364, 206527, 206690, 206853, 207017,
    207180, 207343, 207507, 207670, 207834, 207998, 208162, 208326,
    208490, 208654, 208818, 208982, 209147, 209311, 209476, 209641,
    209806, 209971, 210136, 210301, 210466, 210632, 210797, 210963,
    211128, 211294, 211460, 211626, 211792, 211958, 212125, 212291,
    212458, 212624, 212791, 212958, 213125, 213292, 213459, 213626,
    213793, 213961, 214128, 214296, 214464, 214632, 214800, 214968,
    215136, 215304, 215473, 215641, 215810, 215979, 216147, 216316,
    216485, 216654, 216824, 216993, 217163, 217332, 217502, 217672,
    217842, 218012, 218182, 218352, 218522, 218693, 218863, 219034,
    219205, 219376, 219546, 219718, 219889, 220060, 220232, 220403,
    220575, 220747, 220918, 221090, 221262, 221435, 221607, 221779,
    221952, 222125, 222297, 222470, 222643, 222816, 222990, 223163,
    223336, 223510, 223684, 223857, 224031, 224205, 224379, 224554,
    224728, 224902, 225077, 225252, 225427, 225601, 225777, 225952,
    226127, 226302, 226478, 226653, 226829, 227005, 227181, 227357,
    227533, 227710, 227886, 228063, 228239, 228416, 228593, 228770,
    228947, 229125, 229302, 229479, 229657, 229835, 230013, 230191,
    230369, 230547, 230725, 230904, 231082, 231261, 231440, 231619,
    231798, 231977, 232157, 232336, 232516, 232695, 232875, 233055,
    233235, 233415, 233595, 233776, 233956, 234137, 234318, 234499,
    234680, 234861, 235042, 235224, 235405, 235587, 235769, 235951,
    236133, 236315, 236497, 236679, 236862, 237045, 237227, 237410,
    237593, 237777, 237960, 238143, 238327, 238511, 238694, 238878,
    239062, 239247, 239431, 239615, 239800, 239985, 240170, 240355,
    240540, 240725, 240910, 241096, 241281, 241467, 241653, 241839,
    242025, 242212, 242398, 242585, 242771, 242958, 243145, 243332,
    243519, 243707, 243894, 244082, 244270, 244457, 244645, 244834,
    245022, 245210, 245399, 245588, 245776, 245965, 246154, 246344,
    246533, 246723, 246912, 247102, 247292, 247482, 247672, 247863,
    248053, 248244, 248434, 248625, 248816, 249007, 249199, 249390,
    249582, 249774, 249965, 250157, 250350, 250542, 250734, 250927,
    251120, 251312, 251505, 251699, 251892, 252085, 252279, 252473,
    252666, 252860, 253055, 253249, 253443, 253638, 253833, 254027,
    254222, 254418, 254613, 254808, 255004, 255200, 255396, 255592,
    255788, 255984, 256180, 256377, 256574, 256771, 256968, 257165,
    257362, 257560, 257758, 257955, 258153, 258351, 258550, 258748,
    258947, 259145, 259344, 259543, 259742, 259942, 260141, 260341,
    260540, 260740, 260940, 261141, 261341, 261542, 261742, 261943,
    262144, 262345, 262546, 262748, 262949, 263151, 263353, 263555,
    263757, 263960, 264162, 264365, 264568, 264771, 264974, 265177,
    265381, 265585, 265788, 265992, 266196, 266401, 266605, 266810,
    267014, 267219, 267424, 267630, 267835, 268041, 268246, 268452,
    268658, 268864, 269071, 269277, 269484, 269691, 269898, 270105,
    270312, 270520, 270728, 270935, 271143, 271352, 271560, 271768,
    271977, 272186, 272395, 272604, 272813, 273023, 273233, 273442,
    273652, 273863, 274073, 274283, 274494, 274705, 274916, 275127,
    275338, 275550, 275762, 275974, 276186, 276398, 276610, 276823,
    277035, 277248, 277461, 277675, 277888, 278102, 278315, 278529,
    278743, 278958, 279172, 279387, 279602, 279817, 280032, 280247,
    280463, 280678, 280894, 281110, 281326, 281543, 281759, 281976,
    282193, 282410, 282628, 282845, 283063, 283281, 283499, 283717,
    283935, 284154, 284372, 284591, 284810, 285030, 285249, 285469,
    285689, 285909, 286129, 286349, 286570, 286791, 287012, 287233,
    287454, 287676, 287897, 288119, 288341, 288563, 288786, 289009,
    289231, 289454, 289678, 289901, 290124, 290348, 290572, 290796,
    291021, 291245, 291470, 291695, 291920, 292145, 292371, 292596,
    292822, 293048, 293275, 293501, 293728, 293955, 294182, 294409,
    294636, 294864, 295092, 295320, 295548, 295776, 296005, 296234,
    296463, 296692, 296921, 297151, 297381, 297611, 297841, 298071,
    298302, 298533, 298764, 298995, 299226, 299458, 299690, 299922,
    300154, 300387, 300619, 300852, 301085, 301318, 301552, 301785,
    302019, 302253, 302488, 302722, 302957, 303192, 303427, 303662,
    303898, 304133, 304369, 304606, 304842, 305079, 305315, 305552,
    305790, 306027, 306265, 306503, 306741, 306979, 307217, 307456,
    307695, 307934, 308173, 308413, 308653, 308893, 309133, 309374,
    309614, 309855, 310096, 310337, 310579, 310821, 311063, 311305,
    311547, 311790, 312033, 312276, 312519, 312763, 313006, 313250,
    313495, 313739, 313984, 314229, 314474, 314719, 314965, 315210,
    315456, 315703, 315949, 316196, 316443, 316690, 316937, 317185,
    317432, 317681, 317929, 318177, 318426, 318675, 318924, 319174,
    319423, 319673, 319923, 320174, 320424, 320675, 320926, 321178,
    321429, 321681, 321933, 322185, 322438, 322691, 322944, 323197,
    323450, 323704, 323958, 324212, 324467, 324721, 324976, 325231,
    325487, 325742, 325998, 326254, 326511, 326767, 327024, 327281,
    327539, 327796, 328054, 328312, 328570, 328829, 329088, 329347,
    329606, 329866, 330126, 330386, 330646, 330907, 331168, 331429,
    331690, 331952, 332214, 332476, 332738, 333001, 333264, 333527,
    333790, 334054, 334318, 334582, 334846, 335111, 335376, 335641,
    335906, 336172, 336438, 336704, 336971, 337238, 337505, 337772,
    338040, 338307, 338576, 338844, 339113, 339381, 339651, 339920,
    340190, 340460, 340730, 341000, 341271, 341542, 341814, 342085,
    342357, 342629, 342902, 343174, 343447, 343720, 343994, 344268,
    344542, 344816, 345091, 345366, 345641, 345916, 346192, 346468,
    346744, 347021, 347298, 347575, 347852, 348130, 348408, 348686,
    348965, 349243, 349523, 349802, 350082, 350362, 350642, 350922,
    351203, 351484, 351766, 352047, 352329, 352612, 352894, 353177,
    353460, 353744, 354027, 354311, 354596, 354880, 355165, 355451,
    355736, 356022, 356308, 356594, 356881, 357168, 357455, 357743,
    358031, 358319, 358608, 358896, 359186, 359475, 359765, 360055,
    360345, 360636, 360927, 361218, 361509, 361801, 362094, 362386,
    362679, 362972, 363265, 363559, 363853, 364148, 364442, 364737,
    365033, 365328, 365624, 365920, 366217, 366514, 366811, 367109,
    367406, 367705, 368003, 368302, 368601, 368900, 369200, 369500,
    369801, 370101, 370403, 370704, 371006, 371308, 371610, 371913,
    372216, 372519, 372823, 373127, 373431, 373736, 374041, 374346,
    374652, 374958, 375265, 375571, 375878, 376186, 376493, 376802,
    377110, 377419, 377728, 378037, 378347, 378657, 378968, 379278,
    379590, 379901, 380213, 380525, 380838, 381150, 381464, 381777,
    382091, 382405, 382720, 383035, 383350, 383666, 383982, 384299,
    384615, 384932, 385250, 385568, 385886, 386205, 386523, 386843,
    387162, 387482, 387803, 388123, 388444, 388766, 389088, 389410,
    389732, 390055, 390379, 390702, 391026, 391351, 391676, 392001,
    392326, 392652, 392978, 393305, 393632, 393959, 394287, 394615,
    394944, 395273, 395602, 395932, 396262, 396592, 396923, 397254,
    397586, 397918, 398250, 398583, 398916, 399250, 399583, 399918,
    400253, 400588, 400923, 401259, 401595, 401932, 402269, 402606,
    402944, 403283, 403621, 403960, 404300, 404640, 404980, 405320,
    405662, 406003, 406345, 406687, 407030, 407373, 407716, 408060,
    408405, 408749, 409095, 409440, 409786, 410133, 410479, 410827,
    411174, 411522, 411871, 412220, 412569, 412919, 413269, 413620,
    413971, 414322, 414674, 415026, 415379, 415732, 416086, 416440,
    416794, 417149, 417504, 417860, 418216, 418573, 418930, 419287,
    419645, 420004, 420363, 420722, 421082, 421442, 421802, 422163,
    422525, 422887, 423249, 423612, 423975, 424339, 424703, 425068,
    425433, 425798, 426164, 426531, 426898, 427265, 427633, 428001,
    428370, 428739, 429109, 429479, 429850, 430221, 430592, 430964,
    431337, 431710, 432083, 432457, 432831, 433206, 433581, 433957,
    434333, 434710, 435087, 435465, 435843, 436222, 436601, 436981,
    437361, 437741, 438123, 438504, 438886, 439269, 439652, 440035,
    440419, 440804, 441189, 441575, 441961, 442347, 442734, 443122,
    443510, 443898, 444287, 444677, 445067, 445457, 445849, 446240,
    446632, 447025, 447418, 447812, 448206, 448600, 448996, 449391,
    449788, 450184, 450582, 450979, 451378, 451777, 452176, 452576,
    452976, 453377, 453779, 454181, 454583, 454986, 455390, 455794,
    456199, 456604, 457010, 457416, 457823, 458231, 458639, 459047,
    459456, 459866, 460276, 460687, 461098, 461510, 461922, 462335,
    462749, 463163, 463578, 463993, 464409, 464825, 465242, 465659,
    466077, 466496, 466915, 467335, 467755, 468176, 468597, 469020,
    469442, 469865, 470289, 470714, 471139, 471564, 471990, 472417,
    472844, 473272, 473701, 474130, 474559, 474990, 475421, 475852,
    476284, 476717, 477150, 477584, 478019, 478454, 478889, 479326,
    479763, 480200, 480638, 481077, 481517, 481957, 482397, 482839,
    483281, 483723, 484166, 484610, 485054, 485499, 485945, 486391,
    486838, 487286, 487734, 488183, 488632, 489083, 489533, 489985,
    490437, 490890, 491343, 491797, 492252, 492707, 493163, 493620,
    494077, 494535, 494994, 495453, 495913, 496374, 496835, 497297,
    497760, 498223, 498687, 499152, 499617, 500083, 500550, 501017,
    501485, 501954, 502423, 502894, 503364, 503836, 504308, 504781,
    505255, 505729, 506204, 506680, 507156, 507634, 508111, 508590,
    509069, 509549, 510030, 510511, 510994, 511476, 511960, 512444,
    512929, 513415, 513902, 514389, 514877, 515366, 515855, 516345,
    516836, 517328, 517820, 518314, 518807, 519302, 519798, 520294,
    520791, 521288, 521787, 522286, 522786, 523287, 523788, 524291,
    524794, 525297, 525802, 526307, 526813, 527320, 527828, 528337,
    528846, 529356, 529867, 530378, 530891, 531404, 531918, 532433,
    532949, 533465, 533982, 534501, 535019, 535539, 536060, 536581,
    537103, 537626, 538150, 538674, 539200, 539726, 540253, 540781,
    541310, 541840, 542370, 542901, 543433, 543966, 544500, 545035,
    545570, 546107, 546644, 547182, 547721, 548261, 548802, 549343,
    549886, 550429, 550973, 551518, 552064, 552611, 553159, 553707,
    554257, 554807, 555359, 555911, 556464, 557018, 557573, 558128,
    558685, 559243, 559801, 560361, 560921, 561482, 562045, 562608,
    563172, 563737, 564303, 564869, 565437, 566006, 566576, 567146,
    567718, 568290, 568864, 569438, 570014, 570590, 571167, 571745,
    572325, 572905, 573486, 574068, 574651, 575235, 575821, 576407,
    576994, 577582, 578171, 578761, 579352, 579944, 580537, 581131,
    581726, 582322, 582919, 583518, 584117, 584717, 585318, 585920,
    586524, 587128, 587733, 588340, 588947, 589556, 590165, 590776,
    591387, 592000, 592614, 593229, 593845, 594462, 595080, 595699,
    596319, 596940, 597563, 598186, 598811, 599436, 600063, 600691,
    601320, 601950, 602581, 603213, 603847, 604481, 605117, 605754,
    606391, 607030, 607671, 608312, 608954, 609598, 610243, 610889,
    611536, 612184, 612833, 613484, 614135, 614788, 615442, 616098,
    616754, 617412, 618070, 618730, 619392, 620054, 620718, 621382,
    622048, 622716, 623384, 624054, 624724, 625397, 626070, 626744,
    627420, 628097, 628776, 629455, 630136, 630818, 631501, 632186,
    632872, 633559, 634247, 634937, 635628, 636320, 637013, 637708,
    638404, 639102, 639800, 640500, 641202, 641904, 642608, 643314,
    644020, 644728, 645438, 646148, 646860, 647574, 648288, 649004,
    649722, 650440, 651161, 651882, 652605, 653329, 654055, 654782,
    655510, 656240, 656972, 657704, 658438, 659174, 659911, 660649,
    661389, 662130, 662872, 663617, 664362, 665109, 665857, 666607,
    667359, 668111, 668866, 669621, 670379, 671137, 671898, 672659,
    673423, 674187, 674953, 675721, 676490, 677261, 678034, 678807,
    679583, 680360, 681138, 681918, 682700, 683483, 684268, 685054,
    685842, 686631, 687422, 688215, 689009, 689805, 690602, 691401,
    692202, 693004, 693808, 694614, 695421, 696230, 697040, 697853,
    698666, 699482, 700299, 701118, 701938, 702760, 703584, 704410,
    705237, 706066, 706897, 707729, 708563, 709399, 710237, 711076,
    711917, 712760, 713605, 714451, 715299, 716149, 717001, 717854,
    718710, 719567, 720426, 721286, 722149, 723013, 723880, 724748,
    725617, 726489, 727363, 728238, 729115, 729995, 730876, 731759,
    732643, 733530, 734419, 735309, 736202, 737096, 737992, 738891,
    739791, 740693, 741597, 742503, 743411, 744321, 745233, 746147,
    747063, 747981, 748901, 749823, 750747, 751673, 752602, 753532,
    754464, 755398, 756335, 757273, 758213, 759156, 760101, 761048,
    761996, 762947, 763901, 764856, 765813, 766773, 767735, 768698,
    769665, 770633, 771603, 772576, 773551, 774528, 775507, 776488,
    777472, 778458, 779446, 780437, 781429, 782424, 783421, 784421,
    785423, 786427, 787433, 788442, 789453, 790467, 791483, 792501,
    793521, 794544, 795569, 796597, 797627, 798660, 799694, 800732,
    801771, 802814, 803858, 804905, 805955, 807007, 808061, 809118,
    810178, 811240, 812305, 813372, 814441, 815513, 816588, 817665,
    818745, 819828, 820913, 822001, 823091, 824184, 825279, 826378,
    827479, 828582, 829688, 830797, 831909, 833023, 834140, 835260,
    836383, 837508, 838636, 839767, 840900, 842037, 843176, 844318,
    845463, 846610, 847761, 848914, 850070, 851230, 852392, 853556,
    854724, 855895, 857069, 858245, 859425, 860607, 861793, 862981,
    864173, 865367, 866565, 867766, 868969, 870176, 871386, 872599,
    873815, 875034, 876256, 877481, 878710, 879942, 881176, 882415,
    883656, 884900, 886148, 887399, 888653, 889910, 891171, 892435,
    893702, 894973, 896247, 897524, 898805, 900089, 901377, 902667,
    903962, 905259, 906560, 907865, 909173, 910484, 911799, 913118,
    914440, 915766, 917095, 918428, 919764, 921104, 922447, 923794,
    925145, 926500, 927858, 929220, 930585, 931955, 933328, 934704,
    936085, 937469, 938857, 940249, 941645, 943045, 944448, 945855,
    947267, 948682, 950101, 951524, 952951, 954382, 955817, 957256,
    958699, 960146, 961598, 963053, 964512, 965976, 967444, 968915,
    970391, 971872, 973356, 974845, 976338, 977835, 979336, 980842,
    982352, 983866, 985385, 986909, 988436, 989968, 991505, 993046,
    994591, 996141, 997695, 999254, 1000818, 1002386, 1003959, 1005536,
    1007118, 1008705, 1010296, 1011892, 1013493, 1015099, 1016709, 1018324,
    1019944, 1021569, 1023199, 1024833, 1026473, 1028117, 1029766, 1031421,
    1033080, 1034744, 1036414, 1038088, 1039768, 1041453, 1043142, 1044837,
    1046538, 1048243, 1049954, 1051669, 1053391, 1055117, 1056849, 1058586,
    1060329, 1062077, 1063830, 1065589, 1067353, 1069123, 1070899, 1072680,
    1074466, 1076259, 1078057, 1079860, 1081670, 1083485, 1085305, 1087132,
    1088964, 1090803, 1092647, 1094497, 1096353, 1098215, 1100083, 1101956,
    1103836, 1105723, 1107615, 1109513, 1111418, 1113328, 1115245, 1117168,
    1119098, 1121034, 1122976, 1124925, 1126880, 1128841, 1130809, 1132783,
    1134764, 1136752, 1138746, 1140747, 1142755, 1144769, 1146790, 1148818,
    1150853, 1152894, 1154943, 1156998, 1159060, 1161130, 1163206, 1165290,
    1167380, 1169478, 1171583, 1173695, 1175815, 1177941, 1180075, 1182217,
    1184366, 1186522, 1188686, 1190857, 1193036, 1195223, 1197417, 1199619,
    1201829, 1204046, 1206271, 1208504, 1210745, 1212995, 1215252, 1217517,
    1219790, 1222071, 1224360, 1226658, 1228964, 1231278, 1233601, 1235932,
    1238271, 1240619, 1242975, 1245340, 1247714, 1250096, 1252488, 1254887,
    1257296, 1259714, 1262140, 1264575, 1267020, 1269474, 1271936, 1274408,
    1276889, 1279380, 1281879, 1284388, 1286907, 1289435, 1291973, 1294520,
    1297077, 1299643, 1302220, 1304806, 1307402, 1310008, 1312624, 1315251,
    1317887, 1320533, 1323190, 1325857, 1328534, 1331222, 1333921, 1336629,
    1339349, 1342079, 1344820, 1347572, 1350334, 1353108, 1355892, 1358688,
    1361494, 1364312, 1367142, 1369982, 1372834, 1375697, 1378572, 1381459,
    1384357, 1387267, 1390189, 1393123, 1396069, 1399026, 1401996, 1404978,
    1407973, 1410980, 1413999, 1417031, 1420075, 1423132, 1426202, 1429284,
    1432380, 1435489, 1438610, 1441745, 1444893, 1448054, 1451229, 1454417,
    1457619, 1460835, 1464064, 1467307, 1470565, 1473836, 1477121, 1480421,
    1483735, 1487063, 1490406, 1493763, 1497135, 1500522, 1503924, 1507341,
    1510773, 1514220, 1517683, 1521161, 1524654, 1528163, 1531688, 1535228,
    1538785, 1542357, 1545946, 1549551, 1553172, 1556810, 1560465, 1564136,
    1567824, 1571529, 1575251, 1578990, 1582747, 1586521, 1590312, 1594122,
    1597949, 1601794, 1605657, 1609538, 1613438, 1617356, 1621292, 1625248,
    1629222, 1633215, 1637227, 1641259, 1645310, 1649380, 1653470, 1657580,
    1661711, 1665861, 1670031, 1674222, 1678433, 1682666, 1686919, 1691193,
    1695488, 1699805, 1704143, 1708503, 1712884, 1717288, 1721714, 1726162,
    1730633, 1735127, 1739643, 1744182, 1748745, 1753331, 1757941, 1762574,
    1767231, 1771913, 1776619, 1781349, 1786104, 1790884, 1795689, 1800519,
    1805375, 1810257, 1815165, 1820098, 1825058, 1830045, 1835058, 1840099,
    1845166, 1850261, 1855384, 1860534, 1865713, 1870920, 1876156, 1881420,
    1886713, 1892036, 1897388, 1902771, 1908183, 1913625, 1919098, 1924602,
    1930137, 1935703, 1941301, 1946931, 1952593, 1958287, 1964014, 1969774,
    1975567, 1981394, 1987255, 1993150, 1999080, 2005044, 2011043, 2017078,
    2023149, 2029255, 2035398, 2041577, 2047794, 2054048, 2060340, 2066669,
    2073037, 2079444, 2085890, 2092376, 2098901, 2105466, 2112072, 2118719,
    2125407, 2132137, 2138909, 2145724, 2152582, 2159482, 2166427, 2173416,
    2180449, 2187527, 2194651, 2201821, 2209037, 2216300, 2223610, 2230968,
    2238374, 2245828, 2253332, 2260885, 2268489, 2276143, 2283848, 2291605,
    2299415, 2307276, 2315192, 2323160, 2331184, 2339262, 2347396, 2355585,
    2363832, 2372135, 2380497, 2388917, 2397396, 2405934, 2414533, 2423193,
    2431914, 2440698, 2449545, 2458455, 2467430, 2476470, 2485575, 2494747,
    2503986, 2513293, 2522669, 2532114, 2541630, 2551216, 2560874, 2570605,
    2580410, 2590288, 2600242, 2610272, 2620379, 2630563, 2640827, 2651169,
    2661593, 2672098, 2682685, 2693356, 2704111, 2714951, 2725878, 2736893,
    2747996, 2759189, 2770472, 2781847, 2793316, 2804878, 2816536, 2828290,
    2840142, 2852092, 2864143, 2876295, 2888550, 2900909, 2913373, 2925944,
    2938624, 2951412, 2964312, 2977323, 2990449, 3003690, 3017048, 3030524,
    3044121, 3057839, 3071680, 3085646, 3099739, 3113960, 3128312, 3142795,
    3157413, 3172165, 3187056, 3202086, 3217257, 3232572, 3248033, 3263641,
    3279398, 3295308, 3311372, 3327592, 3343971, 3360511, 3377215, 3394084,
    3411122, 3428330, 3445712, 3463270, 3481007, 3498926, 3517029, 3535319,
    3553800, 3572473, 3591343, 3610412, 3629683, 3649161, 3668847, 3688746,
    3708861, 3729195, 3749752, 3770536, 3791551, 3812800, 3834288, 3856018,
    3877994, 3900221, 3922704, 3945445, 3968451, 3991726, 4015274, 4039100,
    4063210, 4087607, 4112299, 4137289, 4162584, 4188188, 4214109, 4240351,
    4266920, 4293823, 4321067, 4348657, 4376600, 4404903, 4433574, 4462619,
    4492045, 4521861, 4552074, 4582692, 4613724, 4645177, 4677060, 4709383,
    4742155, 4775384, 4809081, 4843255, 4877917, 4913077, 4948746, 4984936,
    5021657, 5058922, 5096742, 5135131, 5174101, 5213665, 5253837, 5294632,
    5336064, 5378147, 5420898, 5464333, 5508467, 5553319, 5598905, 5645244,
    5692355, 5740258, 5788971, 5838517, 5888916, 5940192, 5992366, 6045463,
    6099508, 6154526, 6210543, 6267588, 6325689, 6384875, 6445177, 6506627,
    6569258, 6633104, 6698202, 6764588, 6832301, 6901382, 6971872, 7043814,
    7117254, 7192240, 7268821, 7347048, 7426974, 7508657, 7592154, 7677526,
    7764838, 7854157, 7945551, 8039096, 8134867, 8232945, 8333414, 8436363,
    8541885, 8650078, 8761043, 8874891, 8991733, 9111690, 9234889, 9361462,
    9491549, 9625301, 9762872, 9904431, 10050152, 10200222, 10354838, 10514211,
    10678563, 10848131, 11023169, 11203944, 11390744, 11583875, 11783665, 11990463,
    12204646, 12426616, 12656807, 12895682, 13143743, 13401532, 13669630, 13948670,
    14239335, 14542367, 14858573, 15188831, 15534100, 15895426, 16273956, 16670950,
    17087791, 17526008, 17987286, 18473497, 18986718, 19529264, 20103722, 20712993,
    21360343, 22049454, 22784504, 23570245, 24412107, 25316328, 26290101, 27341773,
    28481082, 29719459, 31070412, 32550024, 34177594, 35976483, 37975245, 40209152,
    42722294, 45570516, 48825622, 52581509, 56963371, 62141929, 68356192, 75951396,
    85445391, 97651948, 113927345, 136712888, 170891185, 227854991, 341782571, 683565242,
    2147483647, -683565242, -341782571, -227854991, -170891185, -136712888, -113927345, -97651948,
    -85445391, -75951396, -68356192, -62141929, -56963371, -52581509, -48825622, -45570516,
    -42722294, -40209152, -37975245, -35976483, -34177594, -32550024, -31070412, -29719459,
    -28481082, -27341773, -26290101, -25316328, -24412107, -23570245, -22784504, -22049454,
    -21360343, -20712993, -20103722, -19529264, -18986718, -18473497, -17987286, -17526008,
    -17087791, -16670950, -16273956, -15895426, -15534100, -15188831, -14858573, -14542367,
    -14239335, -13948670, -13669630, -13401532, -13143743, -12895682, -12656807, -12426616,
    -12204646, -11990463, -11783665, -11583875, -11390744, -11203944, -11023169, -10848131,
    -10678563, -10514211, -10354838, -10200222, -10050152, -9904431, -9762872, -9625301,
    -9491549, -9361462, -9234889, -9111690, -8991733, -8874891, -8761043, -8650078,
    -8541885, -8436363, -8333414, -8232945, -8134867, -8039096, -7945551, -7854157,
    -7764838, -7677526, -7592154, -7508657, -7426974, -7347048, -7268821, -7192240,
    -7117254, -7043814, -6971872, -6901382, -6832301, -6764588, -6698202, -6633104,
    -6569258, -6506627, -6445177, -6384875, -6325689, -6267588, -6210543, -6154526,
    -6099508, -6045463, -5992366, -5940192, -5888916, -5838517, -5788971, -5740258,
    -5692355, -5645244, -5598905, -5553319, -5508467, -5464333, -5420898, -5378147,
    -5336064, -5294632, -5253837, -5213665, -5174101, -5135131, -5096742, -5058922,
    -5021657, -4984936, -4948746, -4913077, -4877917, -4843255, -4809081, -4775384,
    -4742155, -4709383, -4677060, -4645177, -4613724, -4582692, -4552074, -4521861,
    -4492045, -4462619, -4433574, -4404903, -4376600, -4348657, -4321067, -4293823,
    -4266920, -4240351, -4214109, -4188188, -4162584, -4137289, -4112299, -4087607,
    -4063210, -4039100, -4015274, -3991726, -3968451, -3945445, -3922704, -3900221,
    -3877994, -3856018, -3834288, -3812800, -3791551, -3770536, -3749752, -3729195,
    -3708861, -3688746, -3668847, -3649161, -3629683, -3610412, -3591343, -3572473,
    -3553800, -3535319, -3517029, -3498926, -3481007, -3463270, -3445712, -3428330,
    -3411122, -3394084, -3377215, -3360511, -3343971, -3327592, -3311372, -3295308,
    -3279398, -3263641, -3248033, -3232572, -3217257, -3202086, -3187056, -3172165,
    -3157413, -3142795, -3128312, -3113960, -3099739, -3085646, -3071680, -3057839,
    -3044121, -3030524, -3017048, -3003690, -2990449, -2977323, -2964312, -2951412,
    -2938624, -2925944, -2913373, -2900909, -2888550, -2876295, -2864143, -2852092,
    -2840142, -2828290, -2816536, -2804878, -2793316, -2781847, -2770472, -2759189,
    -2747996, -2736893, -2725878, -2714951, -2704111, -2693356, -2682685, -2672098,
    -2661593, -2651169, -2640827, -2630563, -2620379, -2610272, -2600242, -2590288,
    -2580410, -2570605, -2560874, -2551216, -2541630, -2532114, -2522669, -2513293,
    -2503986, -2494747, -2485575, -2476470, -2467430, -2458455, -2449545, -2440698,
    -2431914, -2423193, -2414533, -2405934, -2397396, -2388917, -2380497, -2372135,
    -2363832, -2355585, -2347396, -2339262, -2331184, -2323160, -2315192, -2307276,
    -2299415, -2291605, -2283848, -2276143, -2268489, -2260885, -2253332, -2245828,
    -2238374, -2230968, -2223610, -2216300, -2209037, -2201821, -2194651, -2187527,
    -2180449, -2173416, -2166427, -2159482, -2152582, -2145724, -2138909, -2132137,
    -2125407, -2118719, -2112072, -2105466, -2098901, -2092376, -2085890, -2079444,
    -2073037, -2066669, -2060340, -2054048, -2047794, -2041577, -2035398, -2029255,
    -2023149, -2017078, -2011043, -2005044, -1999080, -1993150, -1987255, -1981394,
    -1975567, -1969774, -1964014, -1958287, -1952593, -1946931, -1941301, -1935703,
    -1930137, -1924602, -1919098, -1913625, -1908183, -1902771, -1897388, -1892036,
    -1886713, -1881420, -1876156, -1870920, -1865713, -1860534, -1855384, -1850261,
    -1845166, -1840099, -1835058, -1830045, -1825058, -1820098, -1815165, -1810257,
    -1805375, -1800519, -1795689, -1790884, -1786104, -1781349, -1776619, -1771913,
    -1767231, -1762574, -1757941, -1753331, -1748745, -1744182, -1739643, -1735127,
    -1730633, -1726162, -1721714, -1717288, -1712884, -1708503, -1704143, -1699805,
    -1695488, -1691193, -1686919, -1682666, -1678433, -1674222, -1670031, -1665861,
    -1661711, -1657580, -1653470, -1649380, -1645310, -1641259, -1637227, -1633215,
    -1629222, -1625248, -1621292, -1617356, -1613438, -1609538, -1605657, -1601794,
    -1597949, -1594122, -1590312, -1586521, -1582747, -1578990, -1575251, -1571529,
    -1567824, -1564136, -1560465, -1556810, -1553172, -1549551, -1545946, -1542357,
    -1538785, -1535228, -1531688, -1528163, -1524654, -1521161, -1517683, -1514220,
    -1510773, -1507341, -1503924, -1500522, -1497135, -1493763, -1490406, -1487063,
    -1483735, -1480421, -1477121, -1473836, -1470565, -1467307, -1464064, -1460835,
    -1457619, -1454417, -1451229, -1448054, -1444893, -1441745, -1438610, -1435489,
    -1432380, -1429284, -1426202, -1423132, -1420075, -1417031, -1413999, -1410980,
    -1407973, -1404978, -1401996, -1399026, -1396069, -1393123, -1390189, -1387267,
    -1384357, -1381459, -1378572, -1375697, -1372834, -1369982, -1367142, -1364312,
    -1361494, -1358688, -1355892, -1353108, -1350334, -1347572, -1344820, -1342079,
    -1339349, -1336629, -1333921, -1331222, -1328534, -1325857, -1323190, -1320533,
    -1317887, -1315251, -1312624, -1310008, -1307402, -1304806, -1302220, -1299643,
    -1297077, -1294520, -1291973, -1289435, -1286907, -1284388, -1281879, -1279380,
    -1276889, -1274408, -1271936, -1269474, -1267020, -1264575, -1262140, -1259714,
    -1257296, -1254887, -1252488, -1250096, -1247714, -1245340, -1242975, -1240619,
    -1238271, -1235932, -1233601, -1231278, -1228964, -1226658, -1224360, -1222071,
    -1219790, -1217517, -1215252, -1212995, -1210745, -1208504, -1206271, -1204046,
    -1201829, -1199619, -1197417, -1195223, -1193036, -1190857, -1188686, -1186522,
    -1184366, -1182217, -1180075, -1177941, -1175815, -1173695, -1171583, -1169478,
    -1167380, -1165290, -1163206, -1161130, -1159060, -1156998, -1154943, -1152894,
    -1150853, -1148818, -1146790, -1144769, -1142755, -1140747, -1138746, -1136752,
    -1134764, -1132783, -1130809, -1128841, -1126880, -1124925, -1122976, -1121034,
    -1119098, -1117168, -1115245, -1113328, -1111418, -1109513, -1107615, -1105723,
    -1103836, -1101956, -1100083, -1098215, -1096353, -1094497, -1092647, -1090803,
    -1088964, -1087132, -1085305, -1083485, -1081670, -1079860, -1078057, -1076259,
    -1074466, -1072680, -1070899, -1069123, -1067353, -1065589, -1063830, -1062077,
    -1060329, -1058586, -1056849, -1055117, -1053391, -1051669, -1049954, -1048243,
    -1046538, -1044837, -1043142, -1041453, -1039768, -1038088, -1036414, -1034744,
    -1033080, -1031421, -1029766, -1028117, -1026473, -1024833, -1023199, -1021569,
    -1019944, -1018324, -1016709, -1015099, -1013493, -1011892, -1010296, -1008705,
    -1007118, -1005536, -1003959, -1002386, -1000818, -999254, -997695, -996141,
    -994591, -993046, -991505, -989968, -988436, -986909, -985385, -983866,
    -982352, -980842, -979336, -977835, -976338, -974845, -973356, -971872,
    -970391, -968915, -967444, -965976, -964512, -963053, -961598, -960146,
    -958699, -957256, -955817, -954382, -952951, -951524, -950101, -948682,
    -947267, -945855, -944448, -943045, -941645, -940249, -938857, -937469,
    -936085, -934704, -933328, -931955, -930585, -929220, -927858, -926500,
    -925145, -923794, -922447, -921104, -919764, -918428, -917095, -915766,
    -914440, -913118, -911799, -910484, -909173, -907865, -906560, -905259,
    -903962, -902667, -901377, -900089, -898805, -897524, -896247, -894973,
    -893702, -892435, -891171, -889910, -888653, -887399, -886148, -884900,
    -883656, -882415, -881176, -879942, -878710, -877481, -876256, -875034,
    -873815, -872599, -871386, -870176, -868969, -867766, -866565, -865367,
    -864173, -862981, -861793, -860607, -859425, -858245, -857069, -855895,
    -854724, -853556, -852392, -851230, -850070, -848914, -847761, -846610,
    -845463, -844318, -843176, -842037, -840900, -839767, -838636, -837508,
    -836383, -835260, -834140, -833023, -831909, -830797, -829688, -828582,
    -827479, -826378, -825279, -824184, -823091, -822001, -820913, -819828,
    -818745, -817665, -816588, -815513, -814441, -813372, -812305, -811240,
    -810178, -809118, -808061, -807007, -805955, -804905, -803858, -802814,
    -801771, -800732, -799694, -798660, -797627, -796597, -795569, -794544,
    -793521, -792501, -791483, -790467, -789453, -788442, -787433, -786427,
    -785423, -784421, -783421, -782424, -781429, -780437, -779446, -778458,
    -777472, -776488, -775507, -774528, -773551, -772576, -771603, -770633,
    -769665, -768698, -767735, -766773, -765813, -764856, -763901, -762947,
    -761996, -761048, -760101, -759156, -758213, -757273, -756335, -755398,
    -754464, -753532, -752602, -751673, -750747, -749823, -748901, -747981,
    -747063, -746147, -745233, -744321, -743411, -742503, -741597, -740693,
    -739791, -738891, -737992, -737096, -736202, -735309, -734419, -733530,
    -732643, -731759, -730876, -729995, -729115, -728238, -727363, -726489,
    -725617, -724748, -723880, -723013, -722149, -721286, -720426, -719567,
    -718710, -717854, -717001, -716149, -715299, -714451, -713605, -712760,
    -711917, -711076, -710237, -709399, -708563, -707729, -706897, -706066,
    -705237, -704410, -703584, -702760, -701938, -701118, -700299, -699482,
    -698666, -697853, -697040, -696230, -695421, -694614, -693808, -693004,
    -692202, -691401, -690602, -689805, -689009, -688215, -687422, -686631,
    -685842, -685054, -684268, -683483, -682700, -681918, -681138, -680360,
    -679583, -678807, -678034, -677261, -676490, -675721, -674953, -674187,
    -673423, -672659, -671898, -671137, -670379, -669621, -668866, -668111,
    -667359, -666607, -665857, -665109, -664362, -663617, -662872, -662130,
    -661389, -660649, -659911, -659174, -658438, -657704, -656972, -656240,
    -655510, -654782, -654055, -653329, -652605, -651882, -651161, -650440,
    -649722, -649004, -648288, -647574, -646860, -646148, -645438, -644728,
    -644020, -643314, -642608, -641904, -641202, -640500, -639800, -639102,
    -638404, -637708, -637013, -636320, -635628, -634937, -634247, -633559,
    -632872, -632186, -631501, -630818, -630136, -629455, -628776, -628097,
    -627420, -626744, -626070, -625397, -624724, -624054, -623384, -622716,
    -622048, -621382, -620718, -620054, -619392, -618730, -618070, -617412,
    -616754, -616098, -615442, -614788, -614135, -613484, -612833, -612184,
    -611536, -610889, -610243, -609598, -608954, -608312, -607671, -607030,
    -606391, -605754, -605117, -604481, -603847, -603213, -602581, -601950,
    -601320, -600691, -600063, -599436, -598811, -598186, -597563, -596940,
    -596319, -595699, -595080, -594462, -593845, -593229, -592614, -592000,
    -591387, -590776, -590165, -589556, -588947, -588340, -587733, -587128,
    -586524, -585920, -585318, -584717, -584117, -583518, -582919, -582322,
    -581726, -581131, -580537, -579944, -579352, -578761, -578171, -577582,
    -576994, -576407, -575821, -575235, -574651, -574068, -573486, -572905,
    -572325, -571745, -571167, -570590, -570014, -569438, -568864, -568290,
    -567718, -567146, -566576, -566006, -565437, -564869, -564303, -563737,
    -563172, -562608, -562045, -561482, -560921, -560361, -559801, -559243,
    -558685, -558128, -557573, -557018, -556464, -555911, -555359, -554807,
    -554257, -553707, -553159, -552611, -552064, -551518, -550973, -550429,
    -549886, -549343, -548802, -548261, -547721, -547182, -546644, -546107,
    -545570, -545035, -544500, -543966, -543433, -542901, -542370, -541840,
    -541310, -540781, -540253, -539726, -539200, -538674, -538150, -537626,
    -537103, -536581, -536060, -535539, -535019, -534501, -533982, -533465,
    -532949, -532433, -531918, -531404, -530891, -530378, -529867, -529356,
    -528846, -528337, -527828, -527320, -526813, -526307, -525802, -525297,
    -524794, -524291, -523788, -523287, -522786, -522286, -521787, -521288,
    -520791, -520294, -519798, -519302, -518807, -518314, -517820, -517328,
    -516836, -516345, -515855, -515366, -514877, -514389, -513902, -513415,
    -512929, -512444, -511960, -511476, -510994, -510511, -510030, -509549,
    -509069, -508590, -508111, -507634, -507156, -506680, -506204, -505729,
    -505255, -504781, -504308, -503836, -503364, -502894, -502423, -501954,
    -501485, -501017, -500550, -500083, -499617, -499152, -498687, -498223,
    -497760, -497297, -496835, -496374, -495913, -495453, -494994, -494535,
    -494077, -493620, -493163, -492707, -492252, -491797, -491343, -490890,
    -490437, -489985, -489533, -489083, -488632, -488183, -487734, -487286,
    -486838, -486391, -485945, -485499, -485054, -484610, -484166, -483723,
    -483281, -482839, -482397, -481957, -481517, -481077, -480638, -480200,
    -479763, -479326, -478889, -478454, -478019, -477584, -477150, -476717,
    -476284, -475852, -475421, -474990, -474559, -474130, -473701, -473272,
    -472844, -472417, -471990, -471564, -471139, -470714, -470289, -469865,
    -469442, -469020, -468597, -468176, -467755, -467335, -466915, -466496,
    -466077, -465659, -465242, -464825, -464409, -463993, -463578, -463163,
    -462749, -462335, -461922, -461510, -461098, -460687, -460276, -459866,
    -459456, -459047, -458639, -458231, -457823, -457416, -457010, -456604,
    -456199, -455794, -455390, -454986, -454583, -454181, -453779, -453377,
    -452976, -452576, -452176, -451777, -451378, -450979, -450582, -450184,
    -449788, -449391, -448996, -448600, -448206, -447812, -447418, -447025,
    -446632, -446240, -445849, -445457, -445067, -444677, -444287, -443898,
    -443510, -443122, -442734, -442347, -441961, -441575, -441189, -440804,
    -440419, -440035, -439652, -439269, -438886, -438504, -438123, -437741,
    -437361, -436981, -436601, -436222, -435843, -435465, -435087, -434710,
    -434333, -433957, -433581, -433206, -432831, -432457, -432083, -431710,
    -431337, -430964, -430592, -430221, -429850, -429479, -429109, -428739,
    -428370, -428001, -427633, -427265, -426898, -426531, -426164, -425798,
    -425433, -425068, -424703, -424339, -423975, -423612, -423249, -422887,
    -422525, -422163, -421802, -421442, -421082, -420722, -420363, -420004,
    -419645, -419287, -418930, -418573, -418216, -417860, -417504, -417149,
    -416794, -416440, -416086, -415732, -415379, -415026, -414674, -414322,
    -413971, -413620, -413269, -412919, -412569, -412220, -411871, -411522,
    -411174, -410827, -410479, -410133, -409786, -409440, -409095, -408749,
    -408405, -408060, -407716, -407373, -407030, -406687, -406345, -406003,
    -405662, -405320, -404980, -404640, -404300, -403960, -403621, -403283,
    -402944, -402606, -402269, -401932, -401595, -401259, -400923, -400588,
    -400253, -399918, -399583, -399250, -398916, -398583, -398250, -397918,
    -397586, -397254, -396923, -396592, -396262, -395932, -395602, -395273,
    -394944, -394615, -394287, -393959, -393632, -393305, -392978, -392652,
    -392326, -392001, -391676, -391351, -391026, -390702, -390379, -390055,
    -389732, -389410, -389088, -388766, -388444, -388123, -387803, -387482,
    -387162, -386843, -386523, -386205, -385886, -385568, -385250, -384932,
    -384615, -384299, -383982, -383666, -383350, -383035, -382720, -382405,
    -382091, -381777, -381464, -381150, -380838, -380525, -380213, -379901,
    -379590, -379278, -378968, -378657, -378347, -378037, -377728, -377419,
    -377110, -376802, -376493, -376186, -375878, -375571, -375265, -374958,
    -374652, -374346, -374041, -373736, -373431, -373127, -372823, -372519,
    -372216, -371913, -371610, -371308, -371006, -370704, -370403, -370101,
    -369801, -369500, -369200, -368900, -368601, -368302, -368003, -367705,
    -367406, -367109, -366811, -366514, -366217, -365920, -365624, -365328,
    -365033, -364737, -364442, -364148, -363853, -363559, -363265, -362972,
    -362679, -362386, -362094, -361801, -361509, -361218, -360927, -360636,
    -360345, -360055, -359765, -359475, -359186, -358896, -358608, -358319,
    -358031, -357743, -357455, -357168, -356881, -356594, -356308, -356022,
    -355736, -355451, -355165, -354880, -354596, -354311, -354027, -353744,
    -353460, -353177, -352894, -352612, -352329, -352047, -351766, -351484,
    -351203, -350922, -350642, -350362, -350082, -349802, -349523, -349243,
    -348965, -348686, -348408, -348130, -347852, -347575, -347298, -347021,
    -346744, -346468, -346192, -345916, -345641, -345366, -345091, -344816,
    -344542, -344268, -343994, -343720, -343447, -343174, -342902, -342629,
    -342357, -342085, -341814, -341542, -341271, -341000, -340730, -340460,
    -340190, -339920, -339651, -339381, -339113, -338844, -338576, -338307,
    -338040, -337772, -337505, -337238, -336971, -336704, -336438, -336172,
    -335906, -335641, -335376, -335111, -334846, -334582, -334318, -334054,
    -333790, -333527, -333264, -333001, -332738, -332476, -332214, -331952,
    -331690, -331429, -331168, -330907, -330646, -330386, -330126, -329866,
    -329606, -329347, -329088, -328829, -328570, -328312, -328054, -327796,
    -327539, -327281, -327024, -326767, -326511, -326254, -325998, -325742,
    -325487, -325231, -324976, -324721, -324467, -324212, -323958, -323704,
    -323450, -323197, -322944, -322691, -322438, -322185, -321933, -321681,
    -321429, -321178, -320926, -320675, -320424, -320174, -319923, -319673,
    -319423, -319174, -318924, -318675, -318426, -318177, -317929, -317681,
    -317432, -317185, -316937, -316690, -316443, -316196, -315949, -315703,
    -315456, -315210, -314965, -314719, -314474, -314229, -313984, -313739,
    -313495, -313250, -313006, -312763, -312519, -312276, -312033, -311790,
    -311547, -311305, -311063, -310821, -310579, -310337, -310096, -309855,
    -309614, -309374, -309133, -308893, -308653, -308413, -308173, -307934,
    -307695, -307456, -307217, -306979, -306741, -306503, -306265, -306027,
    -305790, -305552, -305315, -305079, -304842, -304606, -304369, -304133,
    -303898, -303662, -303427, -303192, -302957, -302722, -302488, -302253,
    -302019, -301785, -301552, -301318, -301085, -300852, -300619, -300387,
    -300154, -299922, -299690, -299458, -299226, -298995, -298764, -298533,
    -298302, -298071, -297841, -297611, -297381, -297151, -296921, -296692,
    -296463, -296234, -296005, -295776, -295548, -295320, -295092, -294864,
    -294636, -294409, -294182, -293955, -293728, -293501, -293275, -293048,
    -292822, -292596, -292371, -292145, -291920, -291695, -291470, -291245,
    -291021, -290796, -290572, -290348, -290124, -289901, -289678, -289454,
    -289231, -289009, -288786, -288563, -288341, -288119, -287897, -287676,
    -287454, -287233, -287012, -286791, -286570, -286349, -286129, -285909,
    -285689, -285469, -285249, -285030, -284810, -284591, -284372, -284154,
    -283935, -283717, -283499, -283281, -283063, -282845, -282628, -282410,
    -282193, -281976, -281759, -281543, -281326, -281110, -280894, -280678,
    -280463, -280247, -280032, -279817, -279602, -279387, -279172, -278958,
    -278743, -278529, -278315, -278102, -277888, -277675, -277461, -277248,
    -277035, -276823, -276610, -276398, -276186, -275974, -275762, -275550,
    -275338, -275127, -274916, -274705, -274494, -274283, -274073, -273863,
    -273652, -273442, -273233, -273023, -272813, -272604, -272395, -272186,
    -271977, -271768, -271560, -271352, -271143, -270935, -270728, -270520,
    -270312, -270105, -269898, -269691, -269484, -269277, -269071, -268864,
    -268658, -268452, -268246, -268041, -267835, -267630, -267424, -267219,
    -267014, -266810, -266605, -266401, -266196, -265992, -265788, -265585,
    -265381, -265177, -264974, -264771, -264568, -264365, -264162, -263960,
    -263757, -263555, -263353, -263151, -262949, -262748, -262546, -262345,
    -262144, -261943, -261742, -261542, -261341, -261141, -260940, -260740,
    -260540, -260341, -260141, -259942, -259742, -259543, -259344, -259145,
    -258947, -258748, -258550, -258351, -258153, -257955, -257758, -257560,
    -257362, -257165, -256968, -256771, -256574, -256377, -256180, -255984,
    -255788, -255592, -255396, -255200, -255004, -254808, -254613, -254418,
    -254222, -254027, -253833, -253638, -253443, -253249, -253055, -252860,
    -252666, -252473, -252279, -252085, -251892, -251699, -251505, -251312,
    -251120, -250927, -250734, -250542, -250350, -250157, -249965, -249774,
    -249582, -249390, -249199, -249007, -248816, -248625, -248434, -248244,
    -248053, -247863, -247672, -247482, -247292, -247102, -246912, -246723,
    -246533, -246344, -246154, -245965, -245776, -245588, -245399, -245210,
    -245022, -244834, -244645, -244457, -244270, -244082, -243894, -243707,
    -243519, -243332, -243145, -242958, -242771, -242585, -242398, -242212,
    -242025, -241839, -241653, -241467, -241281, -241096, -240910, -240725,
    -240540, -240355, -240170, -239985, -239800, -239615, -239431, -239247,
    -239062, -238878, -238694, -238511, -238327, -238143, -237960, -237777,
    -237593, -237410, -237227, -237045, -236862, -236679, -236497, -236315,
    -236133, -235951, -235769, -235587, -235405, -235224, -235042, -234861,
    -234680, -234499, -234318, -234137, -233956, -233776, -233595, -233415,
    -233235, -233055, -232875, -232695, -232516, -232336, -232157, -231977,
    -231798, -231619, -231440, -231261, -231082, -230904, -230725, -230547,
    -230369, -230191, -230013, -229835, -229657, -229479, -229302, -229125,
    -228947, -228770, -228593, -228416, -228239, -228063, -227886, -227710,
    -227533, -227357, -227181, -227005, -226829, -226653, -226478, -226302,
    -226127, -225952, -225777, -225601, -225427, -225252, -225077, -224902,
    -224728, -224554, -224379, -224205, -224031, -223857, -223684, -223510,
    -223336, -223163, -222990, -222816, -222643, -222470, -222297, -222125,
    -221952, -221779, -221607, -221435, -221262, -221090, -220918, -220747,
    -220575, -220403, -220232, -220060, -219889, -219718, -219546, -219376,
    -219205, -219034, -218863, -218693, -218522, -218352, -218182, -218012,
    -217842, -217672, -217502, -217332, -217163, -216993, -216824, -216654,
    -216485, -216316, -216147, -215979, -215810, -215641, -215473, -215304,
    -215136, -214968, -214800, -214632, -214464, -214296, -214128, -213961,
    -213793, -213626, -213459, -213292, -213125, -212958, -212791, -212624,
    -212458, -212291, -212125, -211958, -211792, -211626, -211460, -211294,
    -211128, -210963, -210797, -210632, -210466, -210301, -210136, -209971,
    -209806, -209641, -209476, -209311, -209147, -208982, -208818, -208654,
    -208490, -208326, -208162, -207998, -207834, -207670, -207507, -207343,
    -207180, -207017, -206853, -206690, -206527, -206364, -206202, -206039,
    -205876, -205714, -205551, -205389, -205227, -205065, -204903, -204741,
    -204579, -204417, -204256, -204094, -203933, -203772, -203610, -203449,
    -203288, -203127, -202966, -202806, -202645, -202484, -202324, -202164,
    -202003, -201843, -201683, -201523, -201363, -201203, -201044, -200884,
    -200725, -200565, -200406, -200247, -200087, -199928, -199769, -199611,
    -199452, -199293, -199135, -198976, -198818, -198659, -198501, -198343,
    -198185, -198027, -197869, -197711, -197554, -197396, -197239, -197081,
    -196924, -196767, -196610, -196453, -196296, -196139, -195982, -195825,
    -195669, -195512, -195356, -195199, -195043, -194887, -194731, -194575,
    -194419, -194263, -194108, -193952, -193797, -193641, -193486, -193331,
    -193175, -193020, -192865, -192710, -192556, -192401, -192246, -192092,
    -191937, -191783, -191629, -191474, -191320, -191166, -191012, -190858,
    -190705, -190551, -190397, -190244, -190090, -189937, -189784, -189631,
    -189477, -189324, -189172, -189019, -188866, -188713, -188561, -188408,
    -188256, -188103, -187951, -187799, -187647, -187495, -187343, -187191,
    -187039, -186888, -186736, -186585, -186433, -186282, -186131, -185979,
    -185828, -185677, -185526, -185376, -185225, -185074, -184924, -184773,
    -184623, -184472, -184322, -184172, -184022, -183872, -183722, -183572,
    -183422, -183272, -183123, -182973, -182824, -182674, -182525, -182376,
    -182227, -182078, -181929, -181780, -181631, -181482, -181333, -181185,
    -181036, -180888, -180739, -180591, -180443, -180295, -180147, -179999,
    -179851, -179703, -179555, -179408, -179260, -179113, -178965, -178818,
    -178671, -178523, -178376, -178229, -178082, -177935, -177789, -177642,
    -177495, -177349, -177202, -177056, -176909, -176763, -176617, -176471,
    -176325, -176179, -176033, -175887, -175741, -175596, -175450, -175304,
    -175159, -175014, -174868, -174723, -174578, -174433, -174288, -174143,
    -173998, -173853, -173709, -173564, -173419, -173275, -173130, -172986,
    -172842, -172698, -172554, -172409, -172266, -172122, -171978, -171834,
    -171690, -171547, -171403, -171260, -171116, -170973, -170830, -170686,
    -170543, -170400, -170257, -170114, -169972, -169829, -169686, -169544,
    -169401, -169259, -169116, -168974, -168832, -168689, -168547, -168405,
    -168263, -168121, -167979, -167838, -167696, -167554, -167413, -167271,
    -167130, -166988, -166847, -166706, -166565, -166424, -166283, -166142,
    -166001, -165860, -165719, -165579, -165438, -165297, -165157, -165017,
    -164876, -164736, -164596, -164456, -164316, -164176, -164036, -163896,
    -163756, -163616, -163477, -163337, -163198, -163058, -162919, -162779,
    -162640, -162501, -162362, -162223, -162084, -161945, -161806, -161667,
    -161528, -161390, -161251, -161113, -160974, -160836, -160697, -160559,
    -160421, -160283, -160145, -160007, -159869, -159731, -159593, -159455,
    -159318, -159180, -159042, -158905, -158767, -158630, -158493, -158355,
    -158218, -158081, -157944, -157807, -157670, -157533, -157396, -157260,
    -157123, -156986, -156850, -156713, -156577, -156441, -156304, -156168,
    -156032, -155896, -155760, -155624, -155488, -155352, -155216, -155080,
    -154945, -154809, -154674, -154538, -154403, -154267, -154132, -153997,
    -153861, -153726, -153591, -153456, -153321, -153186, -153052, -152917,
    -152782, -152647, -152513, -152378, -152244, -152109, -151975, -151841,
    -151707, -151572, -151438, -151304, -151170, -151036, -150902, -150769,
    -150635, -150501, -150368, -150234, -150100, -149967, -149834, -149700,
    -149567, -149434, -149301, -149167, -149034, -148901, -148768, -148636,
    -148503, -148370, -148237, -148105, -147972, -147839, -147707, -147575,
    -147442, -147310, -147178, -147045, -146913, -146781, -146649, -146517,
    -146385, -146254, -146122, -145990, -145858, -145727, -145595, -145464,
    -145332, -145201, -145069, -144938, -144807, -144676, -144545, -144414,
    -144282, -144152, -144021, -143890, -143759, -143628, -143498, -143367,
    -143236, -143106, -142975, -142845, -142715, -142584, -142454, -142324,
    -142194, -142064, -141934, -141804, -141674, -141544, -141414, -141284,
    -141155, -141025, -140895, -140766, -140636, -140507, -140377, -140248,
    -140119, -139990, -139860, -139731, -139602, -139473, -139344, -139215,
    -139087, -138958, -138829, -138700, -138572, -138443, -138315, -138186,
    -138058, -137929, -137801, -137673, -137544, -137416, -137288, -137160,
    -137032, -136904, -136776, -136648, -136520, -136393, -136265, -136137,
    -136010, -135882, -135754, -135627, -135500, -135372, -135245, -135118,
    -134990, -134863, -134736, -134609, -134482, -134355, -134228, -134101,
    -133975, -133848, -133721, -133594, -133468, -133341, -133215, -133088,
    -132962, -132835, -132709, -132583, -132457, -132330, -132204, -132078,
    -131952, -131826, -131700, -131574, -131449, -131323, -131197, -131071,
    -130946, -130820, -130695, -130569, -130444, -130318, -130193, -130068,
    -129942, -129817, -129692, -129567, -129442, -129317, -129192, -129067,
    -128942, -128817, -128692, -128568, -128443, -128318, -128194, -128069,
    -127945, -127820, -127696, -127571, -127447, -127323, -127199, -127074,
    -126950, -126826, -126702, -126578, -126454, -126330, -126207, -126083,
    -125959, -125835, -125712, -125588, -125464, -125341, -125217, -125094,
    -124970, -124847, -124724, -124601, -124477, -124354, -124231, -124108,
    -123985, -123862, -123739, -123616, -123493, -123370, -123248, -123125,
    -123002, -122880, -122757, -122634, -122512, -122389, -122267, -122145,
    -122022, -121900, -121778, -121655, -121533, -121411, -121289, -121167,
    -121045, -120923, -120801, -120679, -120558, -120436, -120314, -120192,
    -120071, -119949, -119828, -119706, -119585, -119463, -119342, -119220,
    -119099, -118978, -118857, -118736, -118614, -118493, -118372, -118251,
    -118130, -118009, -117888, -117768, -117647, -117526, -117405, -117285,
    -117164, -117043, -116923, -116802, -116682, -116561, -116441, -116321,
    -116200, -116080, -115960, -115840, -115720, -115600, -115479, -115359,
    -115239, -115120, -115000, -114880, -114760, -114640, -114520, -114401,
    -114281, -114161, -114042, -113922, -113803, -113683, -113564, -113445,
    -113325, -113206, -113087, -112967, -112848, -112729, -112610, -112491,
    -112372, -112253, -112134, -112015, -111896, -111777, -111659, -111540,
    -111421, -111303, -111184, -111065, -110947, -110828, -110710, -110591,
    -110473, -110355, -110236, -110118, -110000, -109881, -109763, -109645,
    -109527, -109409, -109291, -109173, -109055, -108937, -108819, -108701,
    -108584, -108466, -108348, -108230, -108113, -107995, -107878, -107760,
    -107643, -107525, -107408, -107290, -107173, -107056, -106938, -106821,
    -106704, -106587, -106470, -106352, -106235, -106118, -106001, -105884,
    -105768, -105651, -105534, -105417, -105300, -105184, -105067, -104950,
    -104834, -104717, -104600, -104484, -104367, -104251, -104135, -104018,
    -103902, -103786, -103669, -103553, -103437, -103321, -103204, -103088,
    -102972, -102856, -102740, -102624, -102508, -102393, -102277, -102161,
    -102045, -101929, -101814, -101698, -101582, -101467, -101351, -101236,
    -101120, -101005, -100889, -100774, -100658, -100543, -100428, -100313,
    -100197, -100082, -99967, -99852, -99737, -99622, -99507, -99392,
    -99277, -99162, -99047, -98932, -98817, -98702, -98588, -98473,
    -98358, -98243, -98129, -98014, -97900, -97785, -97671, -97556,
    -97442, -97327, -97213, -97099, -96984, -96870, -96756, -96642,
    -96527, -96413, -96299, -96185, -96071, -95957, -95843, -95729,
    -95615, -95501, -95387, -95273, -95160, -95046, -94932, -94819,
    -94705, -94591, -94478, -94364, -94250, -94137, -94023, -93910,
    -93797, -93683, -93570, -93457, -93343, -93230, -93117, -93004,
    -92890, -92777, -92664, -92551, -92438, -92325, -92212, -92099,
    -91986, -91873, -91760, -91648, -91535, -91422, -91309, -91197,
    -91084, -90971, -90859, -90746, -90633, -90521, -90408, -90296,
    -90183, -90071, -89959, -89846, -89734, -89622, -89509, -89397,
    -89285, -89173, -89061, -88949, -88836, -88724, -88612, -88500,
    -88388, -88276, -88165, -88053, -87941, -87829, -87717, -87605,
    -87494, -87382, -87270, -87159, -87047, -86935, -86824, -86712,
    -86601, -86489, -86378, -86266, -86155, -86044, -85932, -85821,
    -85710, -85598, -85487, -85376, -85265, -85154, -85042, -84931,
    -84820, -84709, -84598, -84487, -84376, -84265, -84154, -84044,
    -83933, -83822, -83711, -83600, -83490, -83379, -83268, -83157,
    -83047, -82936, -82826, -82715, -82605, -82494, -82384, -82273,
    -82163, -82052, -81942, -81832, -81721, -81611, -81501, -81391,
    -81280, -81170, -81060, -80950, -80840, -80730, -80620, -80510,
    -80400, -80290, -80180, -80070, -79960, -79850, -79740, -79630,
    -79521, -79411, -79301, -79191, -79082, -78972, -78862, -78753,
    -78643, -78534, -78424, -78314, -78205, -78095, -77986, -77877,
    -77767, -77658, -77549, -77439, -77330, -77221, -77111, -77002,
    -76893, -76784, -76675, -76566, -76456, -76347, -76238, -76129,
    -76020, -75911, -75802, -75694, -75585, -75476, -75367, -75258,
    -75149, -75040, -74932, -74823, -74714, -74606, -74497, -74388,
    -74280, -74171, -74063, -73954, -73845, -73737, -73628, -73520,
    -73412, -73303, -73195, -73086, -72978, -72870, -72762, -72653,
    -72545, -72437, -72329, -72220, -72112, -72004, -71896, -71788,
    -71680, -71572, -71464, -71356, -71248, -71140, -71032, -70924,
    -70816, -70708, -70601, -70493, -70385, -70277, -70169, -70062,
    -69954, -69846, -69739, -69631, -69523, -69416, -69308, -69201,
    -69093, -68986, -68878, -68771, -68663, -68556, -68449, -68341,
    -68234, -68126, -68019, -67912, -67805, -67697, -67590, -67483,
    -67376, -67269, -67161, -67054, -66947, -66840, -66733, -66626,
    -66519, -66412, -66305, -66198, -66091, -65984, -65877, -65771,
    -65664, -65557, -65450, -65343, -65236, -65130, -65023, -64916,
    -64810, -64703, -64596, -64490, -64383, -64276, -64170, -64063,
    -63957, -63850, -63744, -63637, -63531, -63425, -63318, -63212,
    -63105, -62999, -62893, -62786, -62680, -62574, -62468, -62361,
    -62255, -62149, -62043, -61937, -61830, -61724, -61618, -61512,
    -61406, -61300, -61194, -61088, -60982, -60876, -60770, -60664,
    -60558, -60452, -60347, -60241, -60135, -60029, -59923, -59818,
    -59712, -59606, -59500, -59395, -59289, -59183, -59078, -58972,
    -58866, -58761, -58655, -58550, -58444, -58339, -58233, -58128,
    -58022, -57917, -57811, -57706, -57600, -57495, -57390, -57284,
    -57179, -57074, -56969, -56863, -56758, -56653, -56548, -56442,
    -56337, -56232, -56127, -56022, -55917, -55811, -55706, -55601,
    -55496, -55391, -55286, -55181, -55076, -54971, -54866, -54761,
    -54657, -54552, -54447, -54342, -54237, -54132, -54027, -53923,
    -53818, -53713, -53608, -53504, -53399, -53294, -53190, -53085,
    -52980, -52876, -52771, -52666, -52562, -52457, -52353, -52248,
    -52144, -52039, -51935, -51830, -51726, -51621, -51517, -51413,
    -51308, -51204, -51099, -50995, -50891, -50786, -50682, -50578,
    -50474, -50369, -50265, -50161, -50057, -49952, -49848, -49744,
    -49640, -49536, -49432, -49328, -49224, -49119, -49015, -48911,
    -48807, -48703, -48599, -48495, -48391, -48287, -48184, -48080,
    -47976, -47872, -47768, -47664, -47560, -47456, -47353, -47249,
    -47145, -47041, -46937, -46834, -46730, -46626, -46523, -46419,
    -46315, -46212, -46108, -46004, -45901, -45797, -45693, -45590,
    -45486, -45383, -45279, -45176, -45072, -44969, -44865, -44762,
    -44658, -44555, -44451, -44348, -44245, -44141, -44038, -43934,
    -43831, -43728, -43624, -43521, -43418, -43315, -43211, -43108,
    -43005, -42902, -42798, -42695, -42592, -42489, -42386, -42282,
    -42179, -42076, -41973, -41870, -41767, -41664, -41561, -41458,
    -41355, -41252, -41149, -41046, -40943, -40840, -40737, -40634,
    -40531, -40428, -40325, -40222, -40119, -40016, -39913, -39811,
    -39708, -39605, -39502, -39399, -39296, -39194, -39091, -38988,
    -38885, -38783, -38680, -38577, -38475, -38372, -38269, -38166,
    -38064, -37961, -37859, -37756, -37653, -37551, -37448, -37346,
    -37243, -37140, -37038, -36935, -36833, -36730, -36628, -36525,
    -36423, -36320, -36218, -36115, -36013, -35911, -35808, -35706,
    -35603, -35501, -35399, -35296, -35194, -35092, -34989, -34887,
    -34785, -34682, -34580, -34478, -34376, -34273, -34171, -34069,
    -33967, -33864, -33762, -33660, -33558, -33456, -33353, -33251,
    -33149, -33047, -32945, -32843, -32741, -32639, -32537, -32434,
    -32332, -32230, -32128, -32026, -31924, -31822, -31720, -31618,
    -31516, -31414, -31312, -31210, -31108, -31006, -30904, -30803,
    -30701, -30599, -30497, -30395, -30293, -30191, -30089, -29987,
    -29886, -29784, -29682, -29580, -29478, -29377, -29275, -29173,
    -29071, -28969, -28868, -28766, -28664, -28562, -28461, -28359,
    -28257, -28156, -28054, -27952, -27851, -27749, -27647, -27546,
    -27444, -27342, -27241, -27139, -27038, -26936, -26834, -26733,
    -26631, -26530, -26428, -26327, -26225, -26123, -26022, -25920,
    -25819, -25717, -25616, -25514, -25413, -25311, -25210, -25109,
    -25007, -24906, -24804, -24703, -24601, -24500, -24399, -24297,
    -24196, -24094, -23993, -23892, -23790, -23689, -23588, -23486,
    -23385, -23284, -23182, -23081, -22980, -22878, -22777, -22676,
    -22574, -22473, -22372, -22271, -22169, -22068, -21967, -21866,
    -21764, -21663, -21562, -21461, -21360, -21258, -21157, -21056,
    -20955, -20854, -20753, -20651, -20550, -20449, -20348, -20247,
    -20146, -20045, -19943, -19842, -19741, -19640, -19539, -19438,
    -19337, -19236, -19135, -19034, -18933, -18832, -18731, -18629,
    -18528, -18427, -18326, -18225, -18124, -18023, -17922, -17821,
    -17720, -17619, -17518, -17417, -17316, -17215, -17115, -17014,
    -16913, -16812, -16711, -16610, -16509, -16408, -16307, -16206,
    -16105, -16004, -15903, -15802, -15702, -15601, -15500, -15399,
    -15298, -15197, -15096, -14995, -14895, -14794, -14693, -14592,
    -14491, -14390, -14290, -14189, -14088, -13987, -13886, -13785,
    -13685, -13584, -13483, -13382, -13281, -13181, -13080, -12979,
    -12878, -12778, -12677, -12576, -12475, -12374, -12274, -12173,
    -12072, -11971, -11871, -11770, -11669, -11569, -11468, -11367,
    -11266, -11166, -11065, -10964, -10864, -10763, -10662, -10561,
    -10461, -10360, -10259, -10159, -10058, -9957, -9857, -9756,
    -9655, -9555, -9454, -9353, -9253, -9152, -9051, -8951,
    -8850, -8749, -8649, -8548, -8448, -8347, -8246, -8146,
    -8045, -7944, -7844, -7743, -7643, -7542, -7441, -7341,
    -7240, -7139, -7039, -6938, -6838, -6737, -6636, -6536,
    -6435, -6335, -6234, -6134, -6033, -5932, -5832, -5731,
    -5631, -5530, -5429, -5329, -5228, -5128, -5027, -4927,
    -4826, -4725, -4625, -4524, -4424, -4323, -4223, -4122,
    -4022, -3921, -3820, -3720, -3619, -3519, -3418, -3318,
    -3217, -3117, -3016, -2916, -2815, -2714, -2614, -2513,
    -2413, -2312, -2212, -2111, -2011, -1910, -1810, -1709,
    -1609, -1508, -1407, -1307, -1206, -1106, -1005, -905,
    -804, -704, -603, -503, -402, -302, -201, -101,
};

inline constexpr std::array<std::int32_t, 256> kSqrtLutQ30 = {
    1073741824, 1075836932, 1077927968, 1080014955, 1082097918, 1084176878, 1086251860, 1088322885,
    1090389977, 1092453157, 1094512449, 1096567873, 1098619452, 1100667207, 1102711159, 1104751329,
    1106787739, 1108820408, 1110849359, 1112874610, 1114896182, 1116914096, 1118928370, 1120939024,
    1122946079, 1124949552, 1126949464, 1128945833, 1130938678, 1132928018, 1134913870, 1136896254,
    1138875187, 1140850688, 1142822774, 1144791462, 1146756771, 1148718717, 1150677318, 1152632591,
    1154584553, 1156533220, 1158478610, 1160420738, 1162359621, 1164295275, 1166227717, 1168156962,
    1170083026, 1172005924, 1173925673, 1175842288, 1177755783, 1179666175, 1181573478, 1183477707,
    1185378878, 1187277004, 1189172100, 1191064181, 1192953261, 1194839354, 1196722475, 1198602637,
    1200479854, 1202354141, 1204225510, 1206093976, 1207959552, 1209822251, 1211682086, 1213539072,
    1215393219, 1217244543, 1219093055, 1220938769, 1222781696, 1224621850, 1226459243, 1228293888,
    1230125796, 1231954981, 1233781453, 1235605226, 1237426310, 1239244719, 1241060463, 1242873554,
    1244684005, 1246491826, 1248297028, 1250099624, 1251899625, 1253697041, 1255491884, 1257284164,
    1259073893, 1260861082, 1262645741, 1264427882, 1266207514, 1267984648, 1269759295, 1271531465,
    1273301169, 1275068416, 1276833217, 1278595583, 1280355523, 1282113046, 1283868164, 1285620886,
    1287371222, 1289119181, 1290864773, 1292608008, 1294348895, 1296087443, 1297823663, 1299557563,
    1301289153, 1303018442, 1304745438, 1306470152, 1308192592, 1309912767, 1311630686, 1313346358,
    1315059792, 1316770996, 1318479979, 1320186750, 1321891318, 1323593690, 1325293875, 1326991882,
    1328687719, 1330381394, 1332072916, 1333762292, 1335449532, 1337134642, 1338817632, 1340498509,
    1342177280, 1343853954, 1345528539, 1347201043, 1348871473, 1350539836, 1352206141, 1353870396,
    1355532607, 1357192782, 1358850929, 1360507055, 1362161168, 1363813274, 1365463381, 1367111497,
    1368757628, 1370401782, 1372043966, 1373684186, 1375322451, 1376958766, 1378593139, 1380225577,
    1381856086, 1383484673, 1385111346, 1386736111, 1388358974, 1389979942, 1391599023, 1393216221,
    1394831545, 1396445000, 1398056593, 1399666331, 1401274219, 1402880265, 1404484474, 1406086852,
    1407687407, 1409286144, 1410883069, 1412478189, 1414071510, 1415663037, 1417252777, 1418840736,
    1420426919, 1422011334, 1423593984, 1425174878, 1426754019, 1428331415, 1429907071, 1431480992,
    1433053185, 1434623654, 1436192407, 1437759448, 1439324782, 1440888416, 1442450355, 1444010605,
    1445569171, 1447126058, 1448681271, 1450234818, 1451786701, 1453336928, 1454885502, 1456432430,
    1457977717, 1459521368, 1461063388, 1462603782, 1464142555, 1465679713, 1467215261, 1468749203,
    1470281545, 1471812291, 1473341447, 1474869018, 1476395008, 1477919422, 1479442266, 1480963544,
    1482483261, 1484001421, 1485518030, 1487033092, 1488546612, 1490058595, 1491569045, 1493077967,
    1494585366, 1496091245, 1497595611, 1499098467, 1500599818, 1502099668, 1503598022, 1505094885,
    1506590260, 1508084153, 1509576567, 1511067507, 1512556978, 1514044983, 1515531527, 1517016615,
};

inline constexpr std::array<std::int32_t, 257> kInvSqrtLutQ30 = {
    1073741824, 1071650796, 1069571937, 1067505129, 1065450257, 1063407206, 1061375863, 1059356116,
    1057347856, 1055350975, 1053365364, 1051390920, 1049427536, 1047475111, 1045533543, 1043602731,
    1041682578, 1039772984, 1037873853, 1035985091, 1034106604, 1032238298, 1030380081, 1028531865,
    1026693558, 1024865073, 1023046322, 1021237220, 1019437682, 1017647623, 1015866961, 1014095614,
    1012333500, 1010580540, 1008836655, 1007101767, 1005375799, 1003658674, 1001950318, 1000250655,
    998559613, 996877119, 995203101, 993537488, 991880210, 990231198, 988590382, 986957697,
    985333074, 983716448, 982107753, 980506924, 978913898, 977328611, 975751001, 974181007,
    972618566, 971063620, 969516107, 967975969, 966443148, 964917586, 963399225, 961888010,
    960383883, 958886792, 957396679, 955913492, 954437177, 952967681, 951504951, 950048937,
    948599586, 947156848, 945720673, 944291011, 942867814, 941451032, 940040618, 938636523,
    937238702, 935847107, 934461692, 933082412, 931709222, 930342076, 928980931, 927625743,
    926276469, 924933065, 923595489, 922263700, 920937655, 919617314, 918302635, 916993578,
    915690104, 914392173, 913099745, 911812782, 910531246, 909255098, 907984300, 906718816,
    905458609, 904203641, 902953878, 901709282, 900469818, 899235452, 898006148, 896781872,
    895562589, 894348266, 893138870, 891934367, 890734723, 889539908, 888349887, 887164630,
    885984104, 884808279, 883637122, 882470604, 881308694, 880151361, 878998575, 877850307,
    876706528, 875567208, 874432318, 873301830, 872175715, 871053945, 869936492, 868823329,
    867714429, 866609763, 865509306, 864413030, 863320910, 862232918, 861149030, 860069218,
    858993459, 857921726, 856853995, 855790241, 854730438, 853674563, 852622592, 851574500,
    850530263, 849489859, 848453263, 847420453, 846391405, 845366097, 844344506, 843326610,
    842312387, 841301814, 840294869, 839291532, 838291779, 837295592, 836302947, 835313824,
    834328203, 833346062, 832367382, 831392141, 830420321, 829451900, 828486860, 827525180,
    826566842, 825611825, 824660110, 823711680, 822766514, 821824594, 820885902, 819950420,
    819018128, 818089009, 817163045, 816240218, 815320510, 814403904, 813490383, 812579929,
    811672525, 810768155, 809866800, 808968445, 808073073, 807180667, 806291212, 805404690,
    804521086, 803640384, 802762568, 801887622, 801015531, 800146279, 799279851, 798416231,
    797555404, 796697356, 795842072, 794989536, 794139734, 793292651, 792448274, 791606586,
    790767575, 789931227, 789097526, 788266459, 787438013, 786612173, 785788926, 784968259,
    784150157, 783334608, 782521599, 781711115, 780903145, 780097675, 779294692, 778494183,
    777696137, 776900539, 776107379, 775316643, 774528319, 773742394, 772958857, 772177696,
    771398898, 770622452, 769848346, 769076568, 768307107, 767539950, 766775087, 766012506,
    765252196, 764494145, 763738342, 762984777, 762233438, 761484314, 760737394, 759992668,
    759250125,
};
}
}
// END FixedPoint/FixedPointPrecomputedLutData.h

#include <array>
#include <bit>
#include <cstdint>
#include <limits>

namespace FIXEDPOINT_NAMESPACE
{
	namespace Private
	{
	inline constexpr std::int32_t TrigLutFracBits = 28;
	inline constexpr std::int32_t TanLutFracBits = 18;
	inline constexpr std::int32_t TrigLutPhaseBits = 14;
	inline constexpr std::int32_t TrigLutSize = 1 << TrigLutPhaseBits;
	inline constexpr std::int32_t TrigPhaseFracBits = 32 - TrigLutPhaseBits;
	inline constexpr std::uint32_t TrigLutPhaseMask = static_cast<std::uint32_t>(TrigLutSize - 1);
	inline constexpr std::uint32_t TrigPhaseFracMask = (1u << TrigPhaseFracBits) - 1u;

	inline constexpr std::int64_t PiRawTrig = 843314857ll;
	inline constexpr std::int64_t TwoPiRawTrig = 1686629713ll;
	inline constexpr std::int64_t HalfPiRawTrig = 421657428ll;
	inline constexpr std::int64_t RadToPhaseMulQ30 = 2734261102ll;
	inline constexpr std::int32_t DegreeToPhaseRecipShiftBits = 40;
	inline constexpr std::int64_t DegreeToPhaseRecipQ40 = ((1ll << DegreeToPhaseRecipShiftBits) + 180ll) / 360ll;

	inline constexpr std::array<std::int64_t, 31> PhaseMulQ30ByFracBits = {
		0ll,
		366986312910250176ll,
		183493156455125088ll,
		91746578227562544ll,
		45873289113781272ll,
		22936644556890636ll,
		11468322278445318ll,
		5734161139222659ll,
		2867080569611330ll,
		1433540284805665ll,
		716770142402832ll,
		358385071201416ll,
		179192535600708ll,
		89596267800354ll,
		44798133900177ll,
		22399066950089ll,
		11199533475044ll,
		5599766737522ll,
		2799883368761ll,
		1399941684381ll,
		699970842190ll,
		349985421095ll,
		174992710548ll,
		87496355274ll,
		43748177637ll,
		21874088818ll,
		10937044409ll,
		5468522205ll,
		2734261102ll,
		1367130551ll,
		683565276ll};

	inline const std::array<std::int32_t, TrigLutSize + 1>& GetSinLutRawTrig()
	{
		return kSinLutRawTrig;
	}

	inline std::uint32_t ToPhaseFromRawTrig(const std::int64_t AngleRawTrig)
	{
		constexpr std::int32_t ShiftBits = 30;
		constexpr std::int64_t Half = 1ll << (ShiftBits - 1);
		const std::int64_t Product = AngleRawTrig * RadToPhaseMulQ30;
		const std::int64_t Sign = AngleRawTrig >> 63; // RadToPhaseMulQ30 is positive.
		const std::int64_t Bias = Half + Sign; // neg: +Half-1, pos: +Half
		const std::int64_t Scaled = (Product + Bias) >> ShiftBits;
		return static_cast<std::uint32_t>(static_cast<std::uint64_t>(Scaled));
	}

	template <std::int32_t FracBits>
	inline std::uint32_t ToPhaseFromFixedRaw(const std::int32_t FixedRaw)
	{
		constexpr std::int64_t MulQ30 = PhaseMulQ30ByFracBits[FracBits];
		constexpr std::int32_t ShiftBits = 30;
		constexpr std::int64_t Half = 1ll << (ShiftBits - 1);
		const std::int64_t Product = static_cast<std::int64_t>(FixedRaw) * MulQ30;
		const std::int64_t Sign = static_cast<std::int64_t>(FixedRaw >> 31); // MulQ30 is positive.
		const std::int64_t Bias = Half + Sign; // neg: +Half-1, pos: +Half
		const std::int64_t Scaled = (Product + Bias) >> ShiftBits;
		return static_cast<std::uint32_t>(static_cast<std::uint64_t>(Scaled));
	}

	template <std::int32_t FracBits>
	inline std::uint32_t ToPhaseFromDegreesRaw(const std::int32_t DegreesRaw)
	{
		constexpr std::int32_t ShiftBits = FracBits + (DegreeToPhaseRecipShiftBits - 32);
		constexpr std::int64_t Half = 1ll << (ShiftBits - 1);
		const std::int64_t Product = static_cast<std::int64_t>(DegreesRaw) * DegreeToPhaseRecipQ40;
		// DegreeToPhaseRecipQ40 is positive; product sign follows DegreesRaw.
		const std::int64_t Sign = static_cast<std::int64_t>(DegreesRaw >> 31);
		const std::int64_t Bias = Half + Sign; // neg: +Half-1, pos: +Half
		const std::int64_t Scaled = (Product + Bias) >> ShiftBits;
		return static_cast<std::uint32_t>(static_cast<std::uint64_t>(Scaled));
	}

	inline std::int32_t SinFromPhase(const std::uint32_t Phase)
	{
		const auto& Table = GetSinLutRawTrig();
		const std::uint32_t Index = (Phase >> TrigPhaseFracBits) & TrigLutPhaseMask;
		return Table[Index];
	}

	inline std::int32_t SinFromPhaseLerp(const std::uint32_t Phase)
	{
		const auto& Table = GetSinLutRawTrig();
		const std::uint32_t Index = (Phase >> TrigPhaseFracBits) & TrigLutPhaseMask;
		const std::uint32_t Frac = Phase & TrigPhaseFracMask;
		const std::int32_t A = Table[Index];
		const std::int32_t B = Table[Index + 1];
		const std::int64_t Delta = static_cast<std::int64_t>(B) - static_cast<std::int64_t>(A);
		const std::int64_t Interp = static_cast<std::int64_t>(A) + ((Delta * static_cast<std::int64_t>(Frac)) >> TrigPhaseFracBits);
		return static_cast<std::int32_t>(Interp);
	}

	inline std::int32_t SinFromRawTrig(std::int64_t AngleRawTrig)
	{
		return SinFromPhase(ToPhaseFromRawTrig(AngleRawTrig));
	}

	inline std::int32_t CosFromRawTrig(const std::int64_t AngleRawTrig)
	{
		return SinFromPhase(ToPhaseFromRawTrig(AngleRawTrig) + 0x40000000u);
	}

	inline void SinCosFromPhase(const std::uint32_t Phase, std::int32_t& OutSinRawTrig, std::int32_t& OutCosRawTrig)
	{
		OutSinRawTrig = SinFromPhase(Phase);
		OutCosRawTrig = SinFromPhase(Phase + 0x40000000u);
	}

	inline void SinCosFromPhaseLerp(const std::uint32_t Phase, std::int32_t& OutSinRawTrig, std::int32_t& OutCosRawTrig)
	{
		OutSinRawTrig = SinFromPhaseLerp(Phase);
		OutCosRawTrig = SinFromPhaseLerp(Phase + 0x40000000u);
	}

	inline const std::array<std::int32_t, TrigLutSize>& GetTanLutRawTrig()
	{
		return kTanLutRawTrig;
	}

	inline std::int32_t TanFromRawTrig(const std::int64_t AngleRawTrig)
	{
		const std::uint32_t Phase = ToPhaseFromRawTrig(AngleRawTrig);
		const std::uint32_t Index = (Phase >> TrigPhaseFracBits) & TrigLutPhaseMask;
		return GetTanLutRawTrig()[Index];
	}

	inline std::int32_t TanFromPhase(const std::uint32_t Phase)
	{
		const std::uint32_t Index = (Phase >> TrigPhaseFracBits) & TrigLutPhaseMask;
		return GetTanLutRawTrig()[Index];
	}

	inline std::int32_t TanFromPhaseLerp(const std::uint32_t Phase)
	{
		const auto& Table = GetTanLutRawTrig();
		const std::uint32_t Index = (Phase >> TrigPhaseFracBits) & TrigLutPhaseMask;
		const std::uint32_t NextIndex = (Index + 1u) & TrigLutPhaseMask;
		const std::uint32_t Frac = Phase & TrigPhaseFracMask;
		const std::int32_t A = Table[Index];
		const std::int32_t B = Table[NextIndex];
		constexpr std::uint32_t Quarter = static_cast<std::uint32_t>(TrigLutSize / 4);
		constexpr std::uint32_t ThreeQuarter = static_cast<std::uint32_t>((TrigLutSize * 3) / 4);
		// tan has discontinuities at +/-pi/2; avoid interpolating across the sign-jump edge.
		if (NextIndex == Quarter || NextIndex == ThreeQuarter)
		{
			return A;
		}
		// In the first bin right after the discontinuity, keep right-side sign stable.
		if (Index == Quarter || Index == ThreeQuarter)
		{
			return (Frac == 0u) ? A : B;
		}
		const std::int64_t Delta = static_cast<std::int64_t>(B) - static_cast<std::int64_t>(A);
		const std::int64_t Interp = static_cast<std::int64_t>(A) + ((Delta * static_cast<std::int64_t>(Frac)) >> TrigPhaseFracBits);
		return static_cast<std::int32_t>(Interp);
	}

	inline void SinCosFromRawTrig(const std::int64_t AngleRawTrig, std::int32_t& OutSinRawTrig, std::int32_t& OutCosRawTrig)
	{
		const std::uint32_t Phase = ToPhaseFromRawTrig(AngleRawTrig);
		OutSinRawTrig = SinFromPhase(Phase);
		OutCosRawTrig = SinFromPhase(Phase + 0x40000000u);
	}

	constexpr std::uint64_t IntegerSqrtU64(std::uint64_t Value)
	{
		std::uint64_t Result = 0;
		std::uint64_t Bit = 1ull << 62;
		while (Bit > Value)
		{
			Bit >>= 2;
		}
		while (Bit != 0)
		{
			if (Value >= Result + Bit)
			{
				Value -= Result + Bit;
				Result = (Result >> 1) + Bit;
			}
			else
			{
				Result >>= 1;
			}
			Bit >>= 2;
		}
		return Result;
	}

	inline constexpr std::int32_t SqrtLutBits = 8;
	inline constexpr std::int32_t SqrtLutSize = 1 << SqrtLutBits;
	inline constexpr std::int32_t Sqrt2Q30 = 1518500250;
	inline constexpr std::int32_t InvSqrt2Q30 = 759250125;
	inline constexpr std::int32_t InvSqrtAffineAQ30 = 1388233523; // 1.2928932188 * 2^30
	inline constexpr std::int32_t InvSqrtAffineBQ30 = 314491699;  // 0.2928932188 * 2^30

	inline const std::array<std::int32_t, SqrtLutSize>& GetSqrtLutQ30()
	{
		return kSqrtLutQ30;
	}

	inline const std::array<std::int32_t, SqrtLutSize + 1>& GetInvSqrtLutQ30()
	{
		return kInvSqrtLutQ30;
	}

	template <std::int32_t FracBits>
	inline std::int32_t InitialInvSqrtRaw(const std::int32_t XRaw)
	{
		if (XRaw <= 0)
		{
			return 0;
		}

		const std::uint32_t Ux = static_cast<std::uint32_t>(XRaw);
		const std::int32_t N = 31 - static_cast<std::int32_t>(std::countl_zero(Ux));
		const std::uint32_t Mq30 = (N >= 30) ? (Ux >> (N - 30)) : (Ux << (30 - N)); // normalized m in [1,2), Q30
		const std::uint32_t Mantissa = Mq30 - (1u << 30);
		constexpr std::uint32_t InvSqrtLutShift = 30 - SqrtLutBits;
		const std::uint32_t Index = Mantissa >> InvSqrtLutShift;
		const std::uint32_t Frac = Mantissa & ((1u << InvSqrtLutShift) - 1u);
		const auto& Lut = GetInvSqrtLutQ30();
		const std::int64_t A = static_cast<std::int64_t>(Lut[Index]);
		const std::int64_t B = static_cast<std::int64_t>(Lut[Index + 1u]);
		std::int64_t YQ30 = A + (((B - A) * static_cast<std::int64_t>(Frac)) >> InvSqrtLutShift);
		const std::int32_t E = N - FracBits;

		if ((E & 1) != 0)
		{
			if (E > 0)
			{
				YQ30 = (YQ30 * static_cast<std::int64_t>(InvSqrt2Q30)) >> 30;
			}
			else
			{
				YQ30 = (YQ30 * static_cast<std::int64_t>(Sqrt2Q30)) >> 30;
			}
		}

		if (E >= 0)
		{
			YQ30 >>= (E / 2);
		}
		else
		{
			YQ30 <<= ((-E) / 2);
		}

		if constexpr (FracBits > 30)
		{
			YQ30 <<= (FracBits - 30);
		}
		else if constexpr (FracBits < 30)
		{
			YQ30 >>= (30 - FracBits);
		}

		if (YQ30 > std::numeric_limits<std::int32_t>::max())
		{
			return std::numeric_limits<std::int32_t>::max();
		}
		return static_cast<std::int32_t>(YQ30);
	}

	template <std::int32_t FracBits>
	inline std::int32_t InitialSqrtRaw(const std::int32_t XRaw)
	{
		if (XRaw <= 0)
		{
			return 0;
		}

		const std::uint32_t Ux = static_cast<std::uint32_t>(XRaw);
		const std::int32_t N = 31 - static_cast<std::int32_t>(std::countl_zero(Ux));
		const std::uint32_t Mq30 = Ux << (30 - N); // normalized m in [1,2), Q30
		const std::uint32_t Mantissa = Mq30 - (1u << 30);
		const std::uint32_t Index = Mantissa >> (30 - SqrtLutBits);

		std::int64_t YQ30 = static_cast<std::int64_t>(GetSqrtLutQ30()[Index]);
		const std::int32_t E = N - FracBits;

		if ((E & 1) != 0)
		{
			if (E > 0)
			{
				YQ30 = (YQ30 * static_cast<std::int64_t>(Sqrt2Q30)) >> 30;
			}
			else
			{
				YQ30 = (YQ30 * static_cast<std::int64_t>(InvSqrt2Q30)) >> 30;
			}
		}

		if (E >= 0)
		{
			YQ30 <<= (E / 2);
		}
		else
		{
			YQ30 >>= ((-E) / 2);
		}

		if constexpr (FracBits > 30)
		{
			YQ30 <<= (FracBits - 30);
		}
		else if constexpr (FracBits < 30)
		{
			YQ30 >>= (30 - FracBits);
		}

		if (YQ30 > std::numeric_limits<std::int32_t>::max())
		{
			return std::numeric_limits<std::int32_t>::max();
		}
		return static_cast<std::int32_t>(YQ30);
	}
	}
}
// END FixedPoint/FixedPointLut.h

#include <array>
#include <limits>
#include <type_traits>

namespace FIXEDPOINT_NAMESPACE
{
	namespace Private
	{
		inline constexpr std::int32_t TrigResultFracBits = 30;
		inline constexpr std::int32_t DegreesToRadiansShiftBits = 37;

		FIXEDPOINT_FORCEINLINE std::int32_t ScaleSignedByFracBitsSaturate(const std::int64_t SignedValue, const std::int32_t FracBits);

		FIXEDPOINT_FORCEINLINE consteval std::int64_t RoundDivToNearestSignedConstexpr(const std::int64_t Numerator, const std::int64_t Denominator)
		{
			const std::int64_t Half = Denominator / 2;
			if (Numerator >= 0)
			{
				return (Numerator + Half) / Denominator;
			}
			return (Numerator - Half) / Denominator;
		}

		FIXEDPOINT_FORCEINLINE consteval std::int64_t QuantizeRatioMulShift(const std::int64_t RatioNumerator, const std::int64_t RatioDenominator, const std::int32_t ShiftBits)
		{
			// Builds round((num / den) * 2^shift) in integer domain.
			const std::int64_t AbsDen = (RatioDenominator >= 0) ? RatioDenominator : -RatioDenominator;
			const std::int64_t SignedNum = (RatioDenominator >= 0) ? RatioNumerator : -RatioNumerator;

			std::int64_t ReducedDen = AbsDen;
			std::int32_t CancelShift = 0;
			while (CancelShift < ShiftBits && (ReducedDen & 1ll) == 0)
			{
				ReducedDen >>= 1;
				++CancelShift;
			}

			const std::int32_t RemainingShift = ShiftBits - CancelShift;
			if (RemainingShift <= 0)
			{
				return RoundDivToNearestSignedConstexpr(SignedNum, ReducedDen);
			}

			const std::int64_t ScaledNumerator = SignedNum << RemainingShift;
			return RoundDivToNearestSignedConstexpr(ScaledNumerator, ReducedDen);
		}

		inline constexpr std::int64_t DegreesToRadiansMulQ37 = QuantizeRatioMulShift(2398762259ll, (1ll << 37), DegreesToRadiansShiftBits);
		static_assert(DegreesToRadiansMulQ37 == 2398762259ll, "DegreesToRadians multiplier must keep exact legacy rounding.");

		FIXEDPOINT_FORCEINLINE constexpr std::int32_t MulShiftRoundToNearestSigned(const std::int64_t Value, const std::int64_t Mul, const std::int32_t ShiftBits)
		{
			const std::int64_t Product = Value * Mul;
			const std::int64_t Half = 1ll << (ShiftBits - 1);
			const std::int64_t Sign = Product >> 63;
			const std::int64_t Bias = Half + Sign; // neg: +Half-1, pos: +Half
			return static_cast<std::int32_t>((Product + Bias) >> ShiftBits);
		}

		template <std::int32_t ShiftBits, std::int64_t Mul>
		FIXEDPOINT_FORCEINLINE constexpr std::int32_t MulShiftRoundToNearestSignedConst(const std::int64_t Value)
		{
			return MulShiftRoundToNearestSigned(Value, Mul, ShiftBits);
		}

		template <std::int32_t FracBits>
		FIXEDPOINT_FORCEINLINE std::int32_t TrigRawToFixedRaw(const std::int32_t TrigRaw)
		{
			if constexpr (FracBits == TrigLutFracBits)
			{
				return TrigRaw;
			}
			else if constexpr (FracBits > TrigLutFracBits)
			{
				return NarrowToSignedWrap(static_cast<std::int64_t>(TrigRaw) << (FracBits - TrigLutFracBits));
			}
			else
			{
				constexpr std::int32_t Shift = TrigLutFracBits - FracBits;
				if (TrigRaw >= 0)
				{
					return TrigRaw >> Shift;
				}
				const std::int64_t AbsRaw = -static_cast<std::int64_t>(TrigRaw);
				return static_cast<std::int32_t>(-(AbsRaw >> Shift));
			}
		}

		template <std::int32_t FracBits>
		FIXEDPOINT_FORCEINLINE std::int32_t TanRawTrigToFixedRaw(const std::int32_t TanRawTrig)
		{
			if constexpr (FracBits > TanLutFracBits)
			{
				return ScaleSignedByFracBitsSaturate(static_cast<std::int64_t>(TanRawTrig), FracBits - TanLutFracBits);
			}
			else if constexpr (FracBits == TanLutFracBits)
			{
				return TanRawTrig;
			}
			else
			{
				constexpr std::int32_t Shift = TanLutFracBits - FracBits;
				if (TanRawTrig >= 0)
				{
					return TanRawTrig >> Shift;
				}
				const std::int64_t AbsRaw = -static_cast<std::int64_t>(TanRawTrig);
				return static_cast<std::int32_t>(-(AbsRaw >> Shift));
			}
		}

		FIXEDPOINT_FORCEINLINE constexpr std::int64_t AbsI64(const std::int64_t Value)
		{
			return Value >= 0 ? Value : -Value;
		}

		FIXEDPOINT_FORCEINLINE std::uint32_t AbsI32ToU32(const std::int32_t Value)
		{
			return Value >= 0 ? static_cast<std::uint32_t>(Value) : static_cast<std::uint32_t>(-static_cast<std::int64_t>(Value));
		}

		FIXEDPOINT_FORCEINLINE std::uint32_t NearestPiUnsignedDistance(const std::uint32_t Phase)
		{
			const std::uint32_t ModPi = Phase & 0x7fffffffu;
			const std::uint32_t DistToPi = 0x80000000u - ModPi;
			return ModPi <= DistToPi ? ModPi : DistToPi;
		}

		FIXEDPOINT_FORCEINLINE std::int32_t NearestPiMultipleSignedDistance(const std::uint32_t Phase)
		{
			const std::int32_t DistZero = static_cast<std::int32_t>(Phase);
			const std::int32_t DistPi = static_cast<std::int32_t>(Phase - 0x80000000u);
			return (AbsI64(static_cast<std::int64_t>(DistZero)) <= AbsI64(static_cast<std::int64_t>(DistPi))) ? DistZero : DistPi;
		}

		FIXEDPOINT_FORCEINLINE std::int32_t ScaleSignedByFracBitsSaturate(const std::int64_t SignedValue, const std::int32_t FracBits)
		{
			if (SignedValue > 0)
			{
				if (FracBits >= 31)
				{
					return std::numeric_limits<std::int32_t>::max();
				}
				const std::int64_t Limit = static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max()) >> FracBits;
				if (SignedValue > Limit)
				{
					return std::numeric_limits<std::int32_t>::max();
				}
				return static_cast<std::int32_t>(SignedValue << FracBits);
			}
			if (SignedValue < 0)
			{
				if (FracBits >= 31)
				{
					return std::numeric_limits<std::int32_t>::min() + 1;
				}
				const std::int64_t AbsValue = -SignedValue;
				const std::int64_t Limit = static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max()) >> FracBits;
				if (AbsValue > Limit)
				{
					return std::numeric_limits<std::int32_t>::min() + 1;
				}
				return static_cast<std::int32_t>(-(AbsValue << FracBits));
			}
			return 0;
		}

		inline constexpr std::int32_t PhaseToRawTrigRecipShiftBits = 30;
		inline constexpr std::int64_t PhaseToRawTrigMulQ30 = ((1ll << 60) + (RadToPhaseMulQ30 / 2)) / RadToPhaseMulQ30;

		FIXEDPOINT_FORCEINLINE std::int32_t PhaseDistanceToRawTrig(const std::int32_t SignedPhaseDistance)
		{
			return MulShiftRoundToNearestSignedConst<PhaseToRawTrigRecipShiftBits, PhaseToRawTrigMulQ30>(
				static_cast<std::int64_t>(SignedPhaseDistance));
		}

		inline constexpr std::int32_t TanReciprocalBucketShift = 8;
		inline constexpr std::int32_t TanReciprocalBucketCount = (8 << 18) >> TanReciprocalBucketShift; // 8192 buckets
		inline constexpr std::int32_t TanReciprocalQBits = 42;

		FIXEDPOINT_FORCEINLINE constexpr std::array<std::int64_t, TanReciprocalBucketCount + 2> BuildTanReciprocalBucketQ42()
		{
			std::array<std::int64_t, TanReciprocalBucketCount + 2> Table{};
			Table[0] = 0;
			for (std::int32_t I = 1; I <= TanReciprocalBucketCount + 1; ++I)
			{
				const std::int64_t Dist = static_cast<std::int64_t>(I) << TanReciprocalBucketShift;
				Table[I] = ((1ll << TanReciprocalQBits) + (Dist / 2)) / Dist;
			}
			return Table;
		}

		inline constexpr std::array<std::int64_t, TanReciprocalBucketCount + 2> TanReciprocalBucketQ42 = BuildTanReciprocalBucketQ42();

		template <std::int32_t FracBits>
		FIXEDPOINT_FORCEINLINE std::int32_t TanRawFromPhaseStable(const std::uint32_t Phase)
		{
			// Around odd multiples of pi/2, lock sign-consistent saturation for immediate neighborhood.
			constexpr std::int32_t SingularitySnapPhase = 20000;
			constexpr std::int32_t SingularityReciprocalPhase = (8 << 18); // eight LUT bins
			const std::uint32_t ShiftedToQuarter = Phase - 0x40000000u;
			const std::uint32_t AbsDistToOddQuarter = NearestPiUnsignedDistance(ShiftedToQuarter);
			if (AbsDistToOddQuarter <= static_cast<std::uint32_t>(SingularityReciprocalPhase))
			{
				const std::int32_t DistQuarter = static_cast<std::int32_t>(Phase - 0x40000000u);
				const std::int32_t DistThreeQuarter = static_cast<std::int32_t>(Phase - 0xc0000000u);
				const std::uint32_t AbsQuarter = AbsI32ToU32(DistQuarter);
				const std::uint32_t AbsThreeQuarter = AbsI32ToU32(DistThreeQuarter);
				const std::int32_t Dist = (AbsQuarter <= AbsThreeQuarter) ? DistQuarter : DistThreeQuarter;
				const std::uint32_t AbsDist = (AbsQuarter <= AbsThreeQuarter) ? AbsQuarter : AbsThreeQuarter;

				if (AbsDist <= static_cast<std::uint32_t>(SingularitySnapPhase))
				{
					return Dist <= 0 ? std::numeric_limits<std::int32_t>::max() : (std::numeric_limits<std::int32_t>::min() + 1);
				}

				std::int32_t Bucket = static_cast<std::int32_t>(AbsDist >> TanReciprocalBucketShift);
				if (Bucket < 1)
				{
					Bucket = 1;
				}
				if (Bucket > TanReciprocalBucketCount)
				{
					Bucket = TanReciprocalBucketCount;
				}
				const std::int32_t Frac = static_cast<std::int32_t>(AbsDist & static_cast<std::uint32_t>((1 << TanReciprocalBucketShift) - 1));
				const std::int64_t R0 = TanReciprocalBucketQ42[Bucket];
				const std::int64_t R1 = TanReciprocalBucketQ42[Bucket + 1];
				const std::int64_t RecipQ42 = R0 + (((R1 - R0) * static_cast<std::int64_t>(Frac)) >> TanReciprocalBucketShift);
				const std::int64_t K = 683565276ll; // round(2^31 / pi)
				const std::int64_t AbsBase = (K * RecipQ42) >> TanReciprocalQBits; // ~= K / abs(Dist)
				const std::int64_t SignedBase = (Dist <= 0) ? AbsBase : -AbsBase;
				return ScaleSignedByFracBitsSaturate(SignedBase, FracBits);
			}

			// Around k*pi, tan(x) ~= x; use phase-distance linearization to improve tiny-angle precision.
			constexpr std::uint32_t ZeroApproxThresholdPhase = 5965232u; // ~= 0.5 degree in phase domain
			if (NearestPiUnsignedDistance(Phase) <= ZeroApproxThresholdPhase)
			{
				const std::int32_t DistPi = NearestPiMultipleSignedDistance(Phase);
				const std::int32_t ApproxRawTrig = PhaseDistanceToRawTrig(DistPi);
				return TrigRawToFixedRaw<FracBits>(ApproxRawTrig);
			}

			return TanRawTrigToFixedRaw<FracBits>(TanFromPhaseLerp(Phase));
		}

	}

	template <std::int32_t FracBits>
	constexpr fixed_t<FracBits> InvSqrt(const fixed_t<FracBits> Value)
	{
		if (Value.raw_value() <= 0)
		{
			return fixed_t<FracBits>::from_raw_unchecked(0);
		}

		if (std::is_constant_evaluated())
		{
			const std::uint64_t ScaledInput = static_cast<std::uint64_t>(static_cast<std::uint32_t>(Value.raw_value())) << FracBits;
			const std::uint64_t Root = Private::IntegerSqrtU64(ScaledInput);
			if (Root == 0)
			{
				return fixed_t<FracBits>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max());
			}
			const std::int64_t Numerator = (1ll << (FracBits * 2));
			const std::int64_t Raw = Numerator / static_cast<std::int64_t>(Root);
			if (Raw > static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max()))
			{
				return fixed_t<FracBits>::from_raw_unchecked(std::numeric_limits<std::int32_t>::max());
			}
			return fixed_t<FracBits>::from_raw_unchecked(static_cast<std::int32_t>(Raw));
		}

		const std::int32_t Raw = Private::InitialInvSqrtRaw<FracBits>(Value.raw_value());
		if (Raw <= 0)
		{
			return fixed_t<FracBits>::from_raw_unchecked(0);
		}
		return fixed_t<FracBits>::from_raw_unchecked(Raw);
	}

	template <std::int32_t FracBits>
	constexpr fixed_t<FracBits> Sqrt(const fixed_t<FracBits> Value)
	{
		if (Value.raw_value() <= 0)
		{
			return fixed_t<FracBits>::from_raw_unchecked(0);
		}

		if (std::is_constant_evaluated())
		{
			const std::uint64_t ScaledInput = static_cast<std::uint64_t>(static_cast<std::uint32_t>(Value.raw_value())) << FracBits;
			const std::uint64_t Root = Private::IntegerSqrtU64(ScaledInput);
			return fixed_t<FracBits>::from_raw_unchecked(static_cast<std::int32_t>(Root));
		}
		return fixed_t<FracBits>::from_raw_unchecked(Private::InitialSqrtRaw<FracBits>(Value.raw_value()));
	}

	template <std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE fixed_t<Private::TrigResultFracBits> Sin(const fixed_t<FracBits> Radians)
	{
		const std::uint32_t Phase = Private::ToPhaseFromFixedRaw<FracBits>(Radians.raw_value());
		const std::int32_t SinRawTrig = Private::SinFromPhaseLerp(Phase);
		return fixed_t<Private::TrigResultFracBits>::from_raw_unchecked(
			Private::TrigRawToFixedRaw<Private::TrigResultFracBits>(SinRawTrig));
	}

	template <std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE fixed_t<Private::TrigResultFracBits> Cos(const fixed_t<FracBits> Radians)
	{
		const std::uint32_t Phase = Private::ToPhaseFromFixedRaw<FracBits>(Radians.raw_value());
		const std::int32_t CosRawTrig = Private::SinFromPhaseLerp(Phase + 0x40000000u);
		return fixed_t<Private::TrigResultFracBits>::from_raw_unchecked(
			Private::TrigRawToFixedRaw<Private::TrigResultFracBits>(CosRawTrig));
	}

	template <std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE fixed_t<FracBits> Tan(const fixed_t<FracBits> Radians)
	{
		// Fast path for common bounded-radian inputs that are far from odd-pi/2 singularities.
		const std::int32_t RadiansRaw = Radians.raw_value();
		const std::uint32_t AbsRadiansRaw = RadiansRaw >= 0
										 ? static_cast<std::uint32_t>(RadiansRaw)
										 : static_cast<std::uint32_t>(-static_cast<std::int64_t>(RadiansRaw));
		constexpr std::uint32_t ZeroApproxRadiansRaw = static_cast<std::uint32_t>(FromFloat<FracBits>(0.008726646259971648).raw_value()); // 0.5 deg in rad
		constexpr std::uint32_t SafeFastRadiansRaw = static_cast<std::uint32_t>(FromFloat<FracBits>(1.2).raw_value());
		if (AbsRadiansRaw <= SafeFastRadiansRaw)
		{
			if (AbsRadiansRaw <= ZeroApproxRadiansRaw)
			{
				return Radians;
			}
			const std::uint32_t FastPhase = Private::ToPhaseFromFixedRaw<FracBits>(RadiansRaw);
			const std::int32_t FastRaw = Private::TanRawTrigToFixedRaw<FracBits>(Private::TanFromPhaseLerp(FastPhase));
			return fixed_t<FracBits>::from_raw_unchecked(FastRaw);
		}

		const std::uint32_t Phase = Private::ToPhaseFromFixedRaw<FracBits>(RadiansRaw);
		const std::int32_t TanRaw = Private::TanRawFromPhaseStable<FracBits>(Phase);
		return fixed_t<FracBits>::from_raw_unchecked(TanRaw);
	}

	template <std::int32_t FracBits>
	constexpr fixed_t<FracBits> DegreesToRadians(const fixed_t<FracBits> Degrees)
	{
		const std::int32_t Raw = Private::MulShiftRoundToNearestSignedConst<Private::DegreesToRadiansShiftBits, Private::DegreesToRadiansMulQ37>(
			static_cast<std::int64_t>(Degrees.raw_value()));
		return fixed_t<FracBits>::from_raw_unchecked(Raw);
	}

	template <std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE fixed_t<Private::TrigResultFracBits> SinDegrees(const fixed_t<FracBits> Degrees)
	{
		const std::uint32_t Phase = Private::ToPhaseFromDegreesRaw<FracBits>(Degrees.raw_value());
		const std::int32_t SinRawTrig = Private::SinFromPhaseLerp(Phase);
		return fixed_t<Private::TrigResultFracBits>::from_raw_unchecked(
			Private::TrigRawToFixedRaw<Private::TrigResultFracBits>(SinRawTrig));
	}

	template <std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE fixed_t<Private::TrigResultFracBits> CosDegrees(const fixed_t<FracBits> Degrees)
	{
		const std::uint32_t Phase = Private::ToPhaseFromDegreesRaw<FracBits>(Degrees.raw_value());
		const std::int32_t CosRawTrig = Private::SinFromPhaseLerp(Phase + 0x40000000u);
		return fixed_t<Private::TrigResultFracBits>::from_raw_unchecked(
			Private::TrigRawToFixedRaw<Private::TrigResultFracBits>(CosRawTrig));
	}

	template <std::int32_t FracBits>
	FIXEDPOINT_FORCEINLINE fixed_t<FracBits> TanDegrees(const fixed_t<FracBits> Degrees)
	{
		// Small-angle fast path in degree domain: tan(x) ~= x(rad), consistent with zero-neighborhood contract.
		constexpr std::int32_t ZeroApproxDegreesRaw = FromFloat<FracBits>(0.5).raw_value();
		const std::int32_t DegreesRaw = Degrees.raw_value();
		const std::uint32_t AbsDegreesRaw = DegreesRaw >= 0
										 ? static_cast<std::uint32_t>(DegreesRaw)
										 : static_cast<std::uint32_t>(-static_cast<std::int64_t>(DegreesRaw));
		if (AbsDegreesRaw <= static_cast<std::uint32_t>(ZeroApproxDegreesRaw))
		{
			return DegreesToRadians(Degrees);
		}

		// Fast path for common degree-domain inputs that are far from +/-90 singularities.
		if constexpr (IsValidFromFloatInput<FracBits>(60.0))
		{
			constexpr std::uint32_t SafeFastDegreesRaw = static_cast<std::uint32_t>(FromFloat<FracBits>(60.0).raw_value());
			if (AbsDegreesRaw <= SafeFastDegreesRaw)
			{
				const std::uint32_t FastPhase = Private::ToPhaseFromDegreesRaw<FracBits>(DegreesRaw);
				const std::int32_t FastRaw = Private::TanRawTrigToFixedRaw<FracBits>(Private::TanFromPhaseLerp(FastPhase));
				return fixed_t<FracBits>::from_raw_unchecked(FastRaw);
			}
		}

		const std::uint32_t Phase = Private::ToPhaseFromDegreesRaw<FracBits>(Degrees.raw_value());
		const std::int32_t TanRaw = Private::TanRawFromPhaseStable<FracBits>(Phase);
		return fixed_t<FracBits>::from_raw_unchecked(TanRaw);
	}
}
// END FixedPoint/FixedPointMath.h

#undef FIXEDPOINT_BUILDING_PUBLIC_HEADER
// END FixedPoint/FixedPoint.h
