#define FIXEDPOINT_NAMESPACE custom_fixed
#include <FixedPoint/FixedPoint.h>

#include <cstdint>
#include <type_traits>

int main()
{
	static_assert(std::is_same_v<custom_fixed::fixed_t<16>::raw_type, std::int32_t>);
	static_assert(sizeof(custom_fixed::fixed_t<16>) == sizeof(std::int32_t));
	static_assert(custom_fixed::FromFloat<16>(1.5).raw_value() == 98304);
	static_assert((custom_fixed::FromFloat<16>(1.0) + custom_fixed::FromFloat<16>(0.5)).raw_value() == 98304);
	static_assert(custom_fixed::Sqrt(custom_fixed::FromFloat<16>(4.0)).raw_value() == custom_fixed::FromFloat<16>(2.0).raw_value());

	return 0;
}
