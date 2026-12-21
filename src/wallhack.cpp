#include "wallhack.hpp"
#include "colors.hpp"
#include "samp/remote_player.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
constexpr int joint(int id) {
	for (int i = 0; i < static_cast<int>(std::size(player_snapshot::joints)); ++i)
		if (player_snapshot::joints[i] == id) return i;
	return -1;
}

constexpr int head = joint(6), top = joint(8), hip = joint(2);
struct edge {
	int a, b;
	constexpr edge(int from, int to) : a(joint(from)), b(joint(to)) {}
};
constexpr edge skeleton[] = {
	{53, 52}, {51, 52}, {43, 42}, {41, 42}, {51, 2}, {41, 2}, {3, 2}, {4, 3}, {4, 22},
	{4, 32}, {32, 33}, {22, 23}, {23, 24}, {33, 34}, {4, 8}, {8, 7}, {8, 6}, {6, 7}
};

struct camera {
	float cx[4]{}, cy[4]{}, cw[4]{};
	ImVec2 size = ImGui::GetIO().DisplaySize;

	camera(const float *view, const float *projection, float scale) {
		for (int row = 0; row < 4; ++row) {
			for (int k = 0; k < 4; ++k) {
				const float v = view[4 * row + k];
				cx[row] += v * projection[4 * k] * (k == 0 ? scale : 1.f);
				cy[row] += v * projection[4 * k + 1] * (k == 1 ? scale : 1.f);
				cw[row] += v * projection[4 * k + 3];
			}
		}
	}

	bool screen(const vector &p, ImVec2 &out) const {
		auto dot = [&](const float *m) { return p.x * m[0] + p.y * m[1] + p.z * m[2] + m[3]; };
		const float w = dot(cw);
		if (!(w >= 1.f)) return false;
		out = {(1.f + dot(cx) / w) * .5f * size.x, (1.f - dot(cy) / w) * .5f * size.y};
		return std::isfinite(out.x) && std::isfinite(out.y);
	}
};

void nametag(ImDrawList &list, ImFont *font, const player_snapshot &player, ImVec2 head_pos) {
	const ImVec2 pos{head_pos.x - 50.f, head_pos.y - 65.f};
	for (float dx : {-1.f, 1.f})
		for (float dy : {-1.f, 1.f})
			list.AddText(font, font->FontSize, {pos.x + dx, pos.y + dy}, IM_COL32_BLACK, player.label);
	list.AddText(font, font->FontSize, pos, player.name_color, player.label);
}

void bar(ImDrawList &list, ImVec2 pos, float value, ImU32 color) {
	if (!std::isfinite(value)) return;
	const float width = std::clamp(value, 0.f, 100.f) * .5f;
	list.AddRectFilled(pos, {pos.x + 52.f, pos.y + 7.f}, 0x55000000);
	list.AddRectFilled({pos.x + 1.f, pos.y + 1.f}, {pos.x + 1.f + width, pos.y + 6.f}, color);
}

void box(ImDrawList &list, const camera &cam, const player_snapshot &player) {
	static constexpr vector corners[] = {
		{.3f,.3f,.3f}, {-.3f,.3f,.3f}, {-.3f,-.3f,.3f}, {.3f,-.3f,.3f},
		{.3f,.3f,-1.7f}, {-.3f,.3f,-1.7f}, {-.3f,-.3f,-1.7f}, {.3f,-.3f,-1.7f}
	};
	ImVec2 pos[8];
	for (int i = 0; i < 8; ++i)
		if (!cam.screen(player.positions[top] + corners[i], pos[i])) return;
	for (int i = 0; i < 4; ++i) {
		int next = (i + 1) % 4;
		list.AddLine(pos[i], pos[next], player.tint);
		list.AddLine(pos[i], pos[i + 4], player.tint);
		list.AddLine(pos[i + 4], pos[next + 4], player.tint);
	}
}
}

void overlay_frame::capture(void *pool, const float *camera_view, const float *proj) {
	count = 0;
	if (!pool || !camera_view || !proj || !settings.act) return;
	std::memcpy(view, camera_view, sizeof(view));
	std::memcpy(projection, proj, sizeof(projection));
	samp::player_pool players_now(pool);
	if (settings.wallhack_lines) {
		auto [x, y, z] = players_now.local_player_pos();
		local = {x, y, z};
	}
	for (int i = 0; i < samp::player_pool::max_player; ++i) {
		if (i == players_now.local_player_id() || !players_now.exists(i)) continue;
		auto remote = players_now.remote_player(i);
		auto &p = players[count];
		const auto skin = remote.skin();
		p.tint = skin < colors::count ? colors::data[skin] : IM_COL32_WHITE;
		if (settings.wallhack_nametags) {
			const auto name = remote.name();
			const int player_id = remote.id();
			if (player_id >= samp::player_pool::max_player) continue;
			std::snprintf(p.label, sizeof(p.label), "%.*s[%d]", static_cast<int>(name.size()),
			              name.empty() ? "" : name.data(), player_id);
			p.name_color = misc::argb_to_abgr(misc::samp_clist_color(player_id));
		}
		if (settings.wallhack_bars) {
			p.health = remote.health();
			p.armour = remote.armour();
		}
		auto ped = remote.gta_ped();
		for (int j = 0; j < static_cast<int>(std::size(p.joints)); ++j) {
			if (settings.wallhack_bones || (j == top && settings.wallhack_boxes) ||
			    (j == hip && settings.wallhack_lines) ||
			    (j == head && (settings.wallhack_nametags || settings.wallhack_bars)))
				p.positions[j] = misc::get_bone_pos(ped, p.joints[j]);
		}
		++count;
	}
}

void overlay_frame::draw(ImFont *font, const float *live_view, float scale) const {
	const camera cam(live_view ? live_view : view, projection, scale);
	auto &list = *ImGui::GetBackgroundDrawList();
	ImVec2 start;
	const bool lines = settings.wallhack_lines && cam.screen(local, start);
	for (int i = 0; i < count; ++i) {
		const auto &p = players[i];
		ImVec2 pos[std::size(p.joints)];
		bool visible[std::size(p.joints)]{};
		if (settings.wallhack_bones) {
			for (int j = 0; j < static_cast<int>(std::size(p.joints)); ++j)
				visible[j] = cam.screen(p.positions[j], pos[j]);
		} else {
			if (settings.wallhack_nametags || settings.wallhack_bars)
				visible[head] = cam.screen(p.positions[head], pos[head]);
			if (lines) visible[hip] = cam.screen(p.positions[hip], pos[hip]);
		}
		if (visible[head]) {
			if (settings.wallhack_nametags) nametag(list, font, p, pos[head]);
			if (settings.wallhack_bars) {
				bar(list, {pos[head].x - 51.f, pos[head].y - 46.f}, p.health, 0xFF0000FF);
				if (p.armour > 0) bar(list, {pos[head].x - 51.f, pos[head].y - 38.f}, p.armour, 0xFFF0F0F0);
			}
		}
		if (settings.wallhack_bones)
			for (auto [a, b] : skeleton)
				if (visible[a] && visible[b]) list.AddLine(pos[a], pos[b], p.tint);
		if (settings.wallhack_boxes) box(list, cam, p);
		if (lines && visible[hip]) list.AddLine(start, pos[hip], p.tint);
	}
}
