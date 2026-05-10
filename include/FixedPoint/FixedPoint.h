#pragma once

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

#include "FixedPointMath.h"

#undef FIXEDPOINT_BUILDING_PUBLIC_HEADER
