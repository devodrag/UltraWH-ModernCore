#include "menu.hpp"
#include <algorithm>
#include <cstdio>

namespace {
struct option {
	const char *title;
	bool display_settings::*value;
};

constexpr option options[] = {
	{"Disable SAMP nametags", &display_settings::disable_samp_nametags},
	{"Clear screenshot", &display_settings::clear_screenshot},
	{"Show nametags", &display_settings::wallhack_nametags},
	{"Show bars", &display_settings::wallhack_bars},
	{"Show bones", &display_settings::wallhack_bones},
	{"Show box", &display_settings::wallhack_boxes},
	{"Show lines", &display_settings::wallhack_lines}
};
constexpr int font_row = static_cast<int>(std::size(options));
constexpr int rows = font_row + 1;
}

bool menu_state::key(UINT msg, WPARAM key, config &cfg) {
	if (msg == WM_KEYUP)
		return key == VK_UP || key == VK_DOWN || key == VK_RETURN || key == VK_LEFT || key == VK_RIGHT;
	if (msg != WM_KEYDOWN) return false;

	if (key == VK_UP) selected = (selected + rows - 1) % rows;
	else if (key == VK_DOWN) selected = (selected + 1) % rows;
	else if (key == VK_RETURN) {
		if (selected == font_row) cfg->font_size = pending_size;
		else {
			auto &value = cfg.settings().*options[selected].value;
			value = !value;
		}
		if (!cfg.save()) OutputDebugStringW(L"UltraWH: cannot save JSON settings.\n");
	} else if (selected == font_row && (key == VK_LEFT || key == VK_RIGHT)) {
		pending_size = std::clamp(pending_size + (key == VK_LEFT ? -1.f : 1.f), 1.f, 100.f);
	} else return false;
	return true;
}

void menu::draw(const menu_state &state, const display_settings &settings) {
	auto row = [&](int i) {
		if (i == state.selected) {
			rect(200.f, 17.f, 0xFF0045FF, true, true, true);
			draw_pos_.x += style_.item_spacing.x;
		}
		outline_text(options[i].title, (settings.*options[i].value) ? 0xFF00D7FF : 0xFFFF9500);
	};
	background(200.f, 300.f);
	outline_text("Ultra WH Settings", 0xFFBEBEBE);
	separator();
	outline_text("Global options", 0xFFBEBEBE);
	for (int i = 0; i < 2; ++i) row(i);
	outline_text("Wallhack options", 0xFFBEBEBE);
	for (int i = 2; i < font_row; ++i) row(i);
	if (state.selected == font_row) {
		rect(200.f, 34.f, 0xFF0045FF, true, true, true);
		draw_pos_.x += style_.item_spacing.x;
	}
	progress_bar("Font size", 0xFF000000, 0xFFFF9500, 0xFF00D7FF, state.pending_size, 100.f);
}

void menu::background(float width, float height) {
	auto [gta_width, gta_height] = ImGui::GetIO().DisplaySize;

	win_start_pos_ = ImVec2(gta_width - width - style_.border_size, gta_height - height - style_.border_size);
	win_end_pos_   = ImVec2(gta_width - style_.border_size, gta_height - style_.border_size);

	auto draw_list = ImGui::GetBackgroundDrawList();

	// [Main rect - 0x96000000]
	draw_list->AddRectFilled(win_start_pos_, win_end_pos_, style_.colors.background);

	// [Borders - 0xFFFF9500]
	// Top
	draw_list->AddRectFilled({ win_start_pos_.x - style_.border_size, win_start_pos_.y - style_.border_size },
							 { win_end_pos_.x + style_.border_size, win_start_pos_.y },
							 style_.colors.border);
	// Bottom
	draw_list->AddRectFilled({ win_start_pos_.x - style_.border_size, win_end_pos_.y },
							 { win_end_pos_.x + style_.border_size, win_end_pos_.y + style_.border_size },
							 style_.colors.border);
	// Left
	draw_list->AddRectFilled({ win_start_pos_.x - style_.border_size, win_start_pos_.y },
							 { win_start_pos_.x, win_end_pos_.y },
							 style_.colors.border);
	// Right
	draw_list->AddRectFilled({ win_end_pos_.x, win_start_pos_.y },
							 { win_end_pos_.x + style_.border_size, win_end_pos_.y },
							 style_.colors.border);

	draw_pos_.x = win_start_pos_.x + style_.item_spacing.x;
	draw_pos_.y = win_start_pos_.y + style_.item_spacing.y;
}

void menu::outline_text(std::string_view text, std::uint32_t color) {
	auto &pos		= draw_pos_;
	auto  draw_list = ImGui::GetBackgroundDrawList();

	// Border
	draw_list->AddText(ImVec2(pos.x + 1, pos.y + 1), IM_COL32_BLACK, text.data());
	draw_list->AddText(ImVec2(pos.x - 1, pos.y - 1), IM_COL32_BLACK, text.data());
	draw_list->AddText(ImVec2(pos.x + 1, pos.y - 1), IM_COL32_BLACK, text.data());
	draw_list->AddText(ImVec2(pos.x - 1, pos.y + 1), IM_COL32_BLACK, text.data());
	// Text itself
	draw_list->AddText(pos, color, text.data());

	auto text_size = ImGui::CalcTextSize(text.data());
	draw_pos_.x	   = win_start_pos_.x + style_.item_spacing.x;
	draw_pos_.y += text_size.y + 1.f + style_.item_spacing.y;
}

void menu::separator() {
	auto draw_list = ImGui::GetBackgroundDrawList();

	draw_list->AddRectFilled({ draw_pos_.x - style_.item_spacing.x, draw_pos_.y },
							 { win_end_pos_.x, draw_pos_.y + style_.border_size },
							 style_.colors.border);

	draw_pos_.x = win_start_pos_.x + style_.item_spacing.x;
	draw_pos_.y += style_.border_size + style_.item_spacing.y;
}

void menu::rect(float width, float height, std::uint32_t color, bool filled, bool is_bg, bool no_margins) {
	auto draw_list = ImGui::GetBackgroundDrawList();

	ImVec2 start;
	ImVec2 end;
	if (no_margins) {
		start = ImVec2(draw_pos_.x - style_.item_spacing.x, draw_pos_.y);
		end	  = ImVec2(draw_pos_.x - style_.item_spacing.x + width, draw_pos_.y + height);
	} else {
		start = ImVec2(draw_pos_.x, draw_pos_.y);
		end	  = ImVec2(draw_pos_.x + width, draw_pos_.y + height);
	}

	if (filled) {
		draw_list->AddRectFilled(start, end, color);
	} else {
		draw_list->AddRect(start, end, color);
	}

	if (!is_bg) {
		draw_pos_.x = win_start_pos_.x + style_.item_spacing.x;
		draw_pos_.y += height + style_.item_spacing.y;
	}
}

void menu::progress_bar(std::string_view text, std::uint32_t border_color, std::uint32_t bar_color, std::uint32_t text_color, float current, float max) {
	static const auto border_width	= 200.f - 2.f * style_.item_spacing.x - 4.f;
	static const auto border_height = 13.f;

	draw_pos_.y += 2.f;

	// border
	auto start_x = draw_pos_.x;
	rect(border_width, border_height, border_color, false, true);
	draw_pos_.x += 2.f;
	draw_pos_.y += 2.f;

	// bar itself
	auto max_width	   = border_width - 4.f;
	auto current_width = max_width * (current / max);
	rect(current_width, border_height - 4.f, bar_color, true, false);
	draw_pos_.x += 2.f;

	// text
	char label[64]{};
	std::snprintf(label, sizeof(label), "%.*s = %.2f/%.2f", static_cast<int>(text.size()), text.data(), current, max);
	draw_pos_.x = start_x;
	outline_text(label, text_color);

	draw_pos_.x = win_start_pos_.x + style_.item_spacing.x;
	draw_pos_.y += 17.f + style_.item_spacing.y;
}
