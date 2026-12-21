#include "base.hpp"
#include "lib.hpp"
#include <windows.h>

namespace {
std::uintptr_t net_game() {
	static constexpr std::uintptr_t info[] = { 0, 0x21A0F8, 0x26E8DC };
	const auto version = static_cast<int>(samp::ver());
	if (!version) return 0;
	return *reinterpret_cast<const std::uintptr_t *>(samp::lib() + info[version]);
}
}

void *samp::current_player_pool() {
	// Both levels may be replaced during a reconnect, even when samp.dll stays loaded.
	static constexpr std::uintptr_t pools[] = { 0, 0x3CD, 0x3DE };
	static constexpr std::uintptr_t players[] = { 0, 0x18, 0x8 };
	const auto version = static_cast<int>(ver());
	const auto base = net_game();
	if (!base) return nullptr;
	const auto pool = *reinterpret_cast<const std::uintptr_t *>(base + pools[version]);
	if (!pool) return nullptr;
	return *reinterpret_cast<void *const *>(pool + players[version]);
}

void samp::sync_nametags(bool hide) {
	// SAMP-API CNetGame::m_pSettings and SNetSettings::m_bNameTags (packed R1 and R3-1).
	static constexpr std::uintptr_t settings[] = { 0, 0x3C5, 0x3D5 };
	static std::uintptr_t owner = 0;
	static unsigned char *changed = nullptr;
	if (!hide && !changed) return;
#ifdef _MSC_VER
	__try {
#endif
		const auto base = net_game();
		auto *ptr = base ? *reinterpret_cast<unsigned char *const *>(base + settings[static_cast<int>(ver())]) : nullptr;
		if (owner != base || changed != ptr) changed = nullptr;
		if (!ptr) return;
		auto &visible = ptr[0x38];
		if (hide && visible == 1) {
			visible = 0;
			owner = base;
			changed = ptr;
		} else if (!hide && changed) {
			if (!visible) visible = 1;
			changed = nullptr;
		}
#ifdef _MSC_VER
	} __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
		changed = nullptr;
	}
#endif
}
