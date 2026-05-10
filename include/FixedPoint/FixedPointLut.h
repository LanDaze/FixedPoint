#pragma once

#ifndef FIXEDPOINT_BUILDING_PUBLIC_HEADER
#error "FixedPoint.h is the only public FixedPoint include. Include <FixedPoint/FixedPoint.h> instead."
#endif

#include "FixedPoint.h"
#include "FixedPointOps.h"
#include "FixedPointPrecomputedLutData.h"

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
