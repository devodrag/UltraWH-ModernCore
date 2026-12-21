#include "plugin.hpp"
#include "colors.hpp"
#include "samp/base.hpp"

namespace {
// A disconnect can invalidate the client pool between two frames. Discard partial snapshots.
void capture_players(overlay_frame &frame, const float *view, const float *projection) {
#ifdef _MSC_VER
	__try {
#endif
		frame.capture(samp::current_player_pool(), view, projection);
#ifdef _MSC_VER
	} __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
		frame.count = 0;
	}
#endif
}
}

bool overlay_plugin::init(const std::filesystem::path &module) {
	if (ready_) return true;
	auto &cfg = config::instance();
	if (!cfg.load(module)) OutputDebugStringW(L"UltraWH: cannot load settings, using defaults.\n");
	colors::init();
	menu_ = {0, cfg->font_size};
	ready_ = true;
	return true;
}

bool overlay_plugin::key(UINT msg, WPARAM key) {
	if (!ready_) return false;
	auto &cfg = config::instance();
	if (msg == WM_KILLFOCUS) {
		clean_key_ = false;
		return false;
	}
	if (key == VK_F8 && cfg->clear_screenshot) {
		clean_key_ = msg == WM_KEYDOWN;
		clean_frame_ = true;
	}
	if (cfg->menu && menu_.key(msg, key, cfg)) return true;
	if (msg == WM_KEYUP) {
		if (key == cfg->act_key) cfg->act = !cfg->act;
		else if (key == cfg->menu_key) cfg->menu = !cfg->menu;
	}
	return false;
}

bool overlay_plugin::hide_tags() const {
	if (!ready_ || clean_key_ || clean_frame_) return false;
	const auto &cfg = config::instance();
	return cfg->act && cfg->disable_samp_nametags;
}

bool overlay_plugin::present_proxy(IDirect3DDevice9 *device, bool has_samp) {
	if (!ready_ || !device) return false;
	// GTA 1.0 US keeps its screen transform even when HUD code replaces D3DTS_VIEW with identity.
	// Convert the original x/z, y/z projection to clip space for the common drawing path.
	static constexpr float projection[16] = {
		2, 0, 0, 0,  0, -2, 0, 0,  -1, 1, 0, 1,  0, 0, 0, 0
	};
	const auto *camera = has_samp ? reinterpret_cast<const float *>(0xB6FA2C) : nullptr;
	prepare(0, 0, camera, projection);
	return renderer_.draw_proxy(frames_[0], device);
}

void overlay_plugin::prepare(std::uint32_t slot, std::uint64_t id, const float *view, const float *projection) {
	if (!ready_ || slot >= std::size(frames_)) return;
	auto &frame = frames_[slot];
	frame.id = id;
	frame.settings = config::instance().settings();
	frame.controls = menu_;
	frame.count = 0;
	if (clean_key_ || clean_frame_) {
		frame.settings.act = frame.settings.menu = false;
		clean_frame_ = false;
		return;
	}
	if (frame.settings.act && view && projection) capture_players(frame, view, projection);
}

bool overlay_plugin::draw(std::uint32_t slot, std::uint64_t id, ID3D11Device *device, ID3D11DeviceContext *context,
                  ID3D11RenderTargetView *target, UINT width, UINT height, const float *live, float scale) {
	if (slot >= std::size(frames_) || frames_[slot].id != id) return false;
	return renderer_.draw(frames_[slot], device, context, target, width, height, live, scale);
}

void overlay_plugin::shutdown() {
	renderer_.shutdown();
	ready_ = clean_key_ = clean_frame_ = false;
	for (auto &frame : frames_) {
		frame.id = 0;
		frame.settings = {};
		frame.count = 0;
	}
}
