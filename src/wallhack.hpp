#pragma once
#include "menu.hpp"
#include "misc.hpp"
#include "samp/player_pool.hpp"
#include <array>

struct player_snapshot {
	// Only the joints referenced by the original drawing options are sampled.
	static constexpr int joints[] = {2, 3, 4, 6, 7, 8, 22, 23, 24, 32, 33, 34, 41, 42, 43, 51, 52, 53};
	vector positions[std::size(joints)];
	std::uint32_t tint;
	std::uint32_t name_color;
	float health, armour;
	char label[40];
};

struct overlay_frame {
	std::uint64_t id;
	display_settings settings;
	menu_state controls;
	float view[16], projection[16];
	vector local;
	int count;
	player_snapshot players[samp::player_pool::max_player];

	void capture(void *pool, const float *camera, const float *proj);
	void draw(ImFont *font, const float *live_view, float scale) const;
};
