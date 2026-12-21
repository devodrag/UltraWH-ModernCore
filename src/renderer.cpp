#include "renderer.hpp"
#include "tahoma.hpp"
#include <backends/imgui_impl_dx11.h>
#include <backends/imgui_impl_dx9.h>

bool renderer::init(ID3D11Device *device, ID3D11DeviceContext *immediate, IDirect3DDevice9 *proxy) {
	if (device_ != device || immediate_ != immediate || proxy_ != proxy) shutdown();
	if (context_) return true;
	IMGUI_CHECKVERSION();
	context_ = ImGui::CreateContext();
	ImGui::SetCurrentContext(context_);
	auto &io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange;
	auto &style = ImGui::GetStyle();
	style.AntiAliasedLines = false;
	style.AntiAliasedFill = false;
	style.AntiAliasedLinesUseTex = false;
	if (!(proxy ? ImGui_ImplDX9_Init(proxy) : ImGui_ImplDX11_Init(device, immediate))) {
		ImGui::DestroyContext(context_);
		context_ = nullptr;
		return false;
	}
	device_ = device;
	immediate_ = immediate;
	proxy_ = proxy;
	return true;
}

bool renderer::fonts(float size) {
	if (font_ && font_->FontSize == size) return true;
	if (proxy_) ImGui_ImplDX9_InvalidateDeviceObjects();
	else ImGui_ImplDX11_InvalidateDeviceObjects();
	auto &io = ImGui::GetIO();
	io.Fonts->Clear();
	ImFontConfig config;
	config.GlyphExtraSpacing.x = 1.f;
	auto add = [&](float pixels) {
		return io.Fonts->AddFontFromMemoryCompressedBase85TTF(tahoma_compressed_data_base85, pixels, &config);
	};
	ImFont *ui = add(16.f);
	font_ = size == 16.f ? ui : add(size);
	if (!ui || !font_ || !(proxy_ ? ImGui_ImplDX9_CreateDeviceObjects() : ImGui_ImplDX11_CreateDeviceObjects()) ||
	    !io.Fonts->TexID) {
		font_ = nullptr;
		return false;
	}
	return true;
}

ImDrawData *renderer::build(const overlay_frame &frame, UINT width, UINT height, const float *view, float scale) {
	ImGui::SetCurrentContext(context_);
	if (!fonts(frame.settings.font_size)) return nullptr;

	ImGui::GetIO().DisplaySize = {static_cast<float>(width), static_cast<float>(height)};
	if (proxy_) ImGui_ImplDX9_NewFrame();
	else ImGui_ImplDX11_NewFrame();
	ImGui::NewFrame();
	if (frame.settings.act && frame.count > 0) frame.draw(font_, view, scale);
	if (frame.settings.menu) menu_.draw(frame.controls, frame.settings);
	ImGui::Render();
	auto *data = ImGui::GetDrawData();
	return data->TotalVtxCount ? data : nullptr;
}

bool renderer::draw_proxy(const overlay_frame &frame, IDirect3DDevice9 *device) {
	if (!device || (!frame.settings.menu && !(frame.settings.act && frame.count))) return false;
	D3DVIEWPORT9 vp{};
	if (FAILED(device->GetViewport(&vp)) || !vp.Width || !vp.Height || !init(nullptr, nullptr, device))
		return false;
	auto *data = build(frame, vp.Width, vp.Height, nullptr, 1.f);
	if (!data) return false;
	// The game's device belongs to ModernCore. It queues these commands for its own DX11 renderer.
	ImGui_ImplDX9_RenderDrawData(data);
	return true;
}

bool renderer::draw(const overlay_frame &frame, ID3D11Device *device, ID3D11DeviceContext *immediate,
                    ID3D11RenderTargetView *target, UINT width, UINT height, const float *view, float scale) {
	if (!frame.settings.menu && !(frame.settings.act && frame.count)) return false;
	if (!device || !immediate || !target || !width || !height || !init(device, immediate, nullptr)) return false;
	auto *data = build(frame, width, height, view, scale);
	if (!data) return false;

	// ImGui restores pipeline state except the output target. Don't retain a backbuffer over resize.
	ID3D11RenderTargetView *previous = nullptr;
	ID3D11DepthStencilView *depth = nullptr;
	immediate->OMGetRenderTargets(1, &previous, &depth);
	immediate->OMSetRenderTargets(1, &target, nullptr);
	ImGui_ImplDX11_RenderDrawData(data);
	immediate->OMSetRenderTargets(1, &previous, depth);
	if (previous) previous->Release();
	if (depth) depth->Release();
	return true;
}

void renderer::shutdown() {
	if (!context_) return;
	ImGui::SetCurrentContext(context_);
	if (proxy_) ImGui_ImplDX9_Shutdown();
	else ImGui_ImplDX11_Shutdown();
	ImGui::DestroyContext(context_);
	context_ = nullptr;
	device_ = nullptr;
	immediate_ = nullptr;
	proxy_ = nullptr;
	font_ = nullptr;
}
