#include <FixedPoint/FixedPoint.h>

#include <cstdint>
#include <type_traits>

int main()
{
	static_assert(std::is_same_v<fixedpoint::fixed_t<16>::raw_type, std::int32_t>);
	static_assert(fixedpoint::FromFloat<16>(1.5).raw_value() == 98304);
	static_assert((fixedpoint::FromFloat<16>(1.0) + fixedpoint::FromFloat<16>(0.5)).raw_value() == 98304);
	static_assert(fixedpoint::Sqrt(fixedpoint::FromFloat<16>(4.0)).raw_value() == fixedpoint::FromFloat<16>(2.0).raw_value());

	return 0;
}
