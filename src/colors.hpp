#ifndef COLORS_HPP
#define COLORS_HPP

#include <cstdint>

class colors {
public:
	static constexpr auto count = 312;
	static std::uint32_t data[count];

	static void init();
};

#endif // COLORS_HPP
