#include <FixedPoint/FixedPoint.h>

#include <cstdint>
#include <iostream>
#include <type_traits>

int main()
{
	static_assert(std::is_same_v<fixedpoint::fixed_t<16>::raw_type, std::int32_t>);
	static_assert(fixedpoint::supported_integer<std::int32_t>);
	static_assert(fixedpoint::supported_integer<std::uint32_t>);
	static_assert(fixedpoint::supported_integer<std::int64_t>);
	static_assert(fixedpoint::supported_integer<std::uint64_t>);
	static_assert(sizeof(fixedpoint::fixed_t<16>) == sizeof(std::int32_t));
	static_assert(fixedpoint::fixed_t<16>::frac_bits == 16);
	static_assert(std::is_trivially_copyable_v<fixedpoint::fixed_t<16>>);
	static_assert(std::is_standard_layout_v<fixedpoint::fixed_t<16>>);
	static_assert(fixedpoint::is_fixed_point_v<fixedpoint::fixed_t<16>>);
	static_assert(!fixedpoint::is_fixed_point_v<std::int32_t>);

	const fixedpoint::fixed_t<16> one = fixedpoint::FromFloat<16>(1.0);
	const fixedpoint::fixed_t<16> half = fixedpoint::FromFloat<16>(0.5);
	if (static_cast<double>(one + half) != 1.5)
	{
		std::cerr << "FAIL: umbrella-header runtime smoke check\n";
		return 1;
	}

	return 0;
}
