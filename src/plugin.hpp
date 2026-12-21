#pragma once
#include "renderer.hpp"
#include <overlay_client.h>

class overlay_plugin {
	// Owned by the window / game thread.
	menu_state menu_;
	bool ready_ = false;
	bool clean_key_ = false;
	bool clean_frame_ = false;

	// Each slot follows ModernCore's acquire, submit, replay and release cycle.
	overlay_frame frames_[mc::OverlayClientV1::kSlots]{};
	renderer renderer_;

public:
	bool init(const std::filesystem::path &module);
	bool key(UINT msg, WPARAM key);
	bool hide_tags() const;
	bool present_proxy(IDirect3DDevice9 *device, bool has_samp);
	void release_device() { renderer_.shutdown(); }
	void prepare(std::uint32_t slot, std::uint64_t id, const float *view, const float *projection);
	bool draw(std::uint32_t slot, std::uint64_t id, ID3D11Device *device, ID3D11DeviceContext *context,
	          ID3D11RenderTargetView *target, UINT width, UINT height, const float *live, float scale);
	void shutdown();
};
