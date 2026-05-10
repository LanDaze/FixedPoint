#include <FixedPoint/FixedPoint.h>

int main()
{
	constexpr auto one = fixedpoint::FromFloat<16>(1.0);
	static_assert(one.raw_value() == (1 << 16));
	return 0;
}
