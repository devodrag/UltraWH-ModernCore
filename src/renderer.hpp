#pragma once
#include "wallhack.hpp"
#include <d3d11.h>
#include <d3d9.h>

class renderer {
	ImGuiContext *context_ = nullptr;
	ID3D11Device *device_ = nullptr;
	ID3D11DeviceContext *immediate_ = nullptr;
	IDirect3DDevice9 *proxy_ = nullptr;
	ImFont *font_ = nullptr;
	menu menu_;

	bool init(ID3D11Device *device, ID3D11DeviceContext *immediate, IDirect3DDevice9 *proxy);
	bool fonts(float size);
	ImDrawData *build(const overlay_frame &frame, UINT width, UINT height, const float *view, float scale);

public:
	bool draw(const overlay_frame &frame, ID3D11Device *device, ID3D11DeviceContext *immediate,
	          ID3D11RenderTargetView *target, UINT width, UINT height, const float *view, float scale);
	bool draw_proxy(const overlay_frame &frame, IDirect3DDevice9 *device);
	void shutdown();
};
