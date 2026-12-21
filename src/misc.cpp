#include "misc.hpp"


vector misc::get_bone_pos(void *ped, int bone_id) {
	using get_bone_pos_t = void(__thiscall *)(void *, vector *, int, bool);

	vector pos;
	reinterpret_cast<get_bone_pos_t>(0x5E01C0)(ped, &pos, bone_id, true);
	return pos;
}

std::uint32_t misc::samp_clist_color(int id) {
	static constexpr std::uintptr_t offset[] = { 0, 0x216378, 0x151578 };

	auto lib = samp::lib();
	if (!lib) return 0;

	auto ver = static_cast<int>(samp::ver());
	return (reinterpret_cast<std::uint32_t *>(lib + offset[ver])[id] >> 8) | 0xFF000000;
}

std::uint32_t misc::argb_to_abgr(std::uint32_t argb) {
	auto a = (argb >> 24) & 0xFF;
	auto r = (argb >> 16) & 0xFF;
	auto g = (argb >> 8) & 0xFF;
	auto b = argb & 0xFF;
	return (a << 24) | (b << 16) | (g << 8) | r;
}
