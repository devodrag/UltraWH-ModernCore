#ifndef SAMP_LIB_HPP
#define SAMP_LIB_HPP

#include <cstdint>

namespace samp {
	enum class ver : int { unknown = 0,
						   r1 = 1,
						   r3 = 2 };

	[[nodiscard]] std::uintptr_t lib();
	constexpr ver version_from_entry(std::uintptr_t ep) {
		switch (ep) {
			case 0x31DF13: return ver::r1;
			case 0xCC4D0: return ver::r3;
			default: return ver::unknown;
		}
	}
	[[nodiscard]] bool refresh();
	[[nodiscard]] enum ver ver();
} // namespace samp

#endif // SAMP_LIB_HPP
