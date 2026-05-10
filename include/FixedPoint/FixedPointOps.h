#pragma once

#ifndef FIXEDPOINT_BUILDING_PUBLIC_HEADER
#error "FixedPoint.h is the only public FixedPoint include. Include <FixedPoint/FixedPoint.h> instead."
#endif

#include "FixedPoint.h"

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
