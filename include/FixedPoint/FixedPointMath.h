#pragma once

#ifndef FIXEDPOINT_BUILDING_PUBLIC_HEADER
#error "FixedPoint.h is the only public FixedPoint include. Include <FixedPoint/FixedPoint.h> instead."
#endif

#include "FixedPointLut.h"
#include "FixedPointOps.h"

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
