#include "plugin.hpp"
#include <wrl/client.h>
#include <cstdio>
#include <fstream>
#include <memory>

namespace fs = std::filesystem;
using Microsoft::WRL::ComPtr;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); std::exit(1); } } while (false)

struct surface {
	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> context;
	ComPtr<ID3D11Texture2D> texture, staging;
	ComPtr<ID3D11RenderTargetView> target;
	UINT w = 0, h = 0;

	surface(UINT width, UINT height) {
		CHECK(SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0,
		      D3D11_SDK_VERSION, &device, nullptr, &context)));
		resize(width, height);
	}

	void resize(UINT width, UINT height) {
		w = width; h = height;
		target.Reset(); texture.Reset(); staging.Reset();
		D3D11_TEXTURE2D_DESC desc{};
		desc.Width = w; desc.Height = h;
		desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
		desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.BindFlags = D3D11_BIND_RENDER_TARGET;
		CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, &texture)));
		CHECK(SUCCEEDED(device->CreateRenderTargetView(texture.Get(), nullptr, &target)));
		desc.Usage = D3D11_USAGE_STAGING;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		desc.BindFlags = 0;
		CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, &staging)));
		clear();
	}

	void clear() {
		const float black[4]{};
		context->ClearRenderTargetView(target.Get(), black);
	}

	std::uint32_t pixel(UINT x, UINT y) {
		context->CopyResource(staging.Get(), texture.Get());
		D3D11_MAPPED_SUBRESOURCE read{};
		CHECK(SUCCEEDED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &read)));
		const auto row = static_cast<const std::uint8_t *>(read.pData) + read.RowPitch * y;
		auto result = reinterpret_cast<const std::uint32_t *>(row)[x];
		context->Unmap(staging.Get(), 0);
		return result;
	}
};

void check_export(const char *file) {
	auto dll = LoadLibraryA(file);
	CHECK(dll);
	for (const char *symbol : {"UltraWH_Present", "UltraWH_DeviceLost", "UltraWH_Close"})
		CHECK(GetProcAddress(dll, symbol));
	const auto *client = reinterpret_cast<const mc::OverlayClientV1 *>(GetProcAddress(dll, "ModernCoreOverlayV1"));
	CHECK(client && client->size == sizeof(*client));
	CHECK(client->draw && client->key && client->prepare && client->hidePlayerTags && client->shutdown);
	client->prepare(0, 1, nullptr, nullptr);
	CHECK(!client->key(WM_KEYUP, VK_F5) && !client->hidePlayerTags());
	CHECK(!client->draw(0, 1, nullptr, nullptr, nullptr, 0, 0, nullptr, 1.f));
	client->shutdown();
	CHECK(FreeLibrary(dll));
}

void check_config(const fs::path &module, const fs::path &path) {
	auto &cfg = config::instance();
	CHECK(cfg.load(module) && fs::exists(path));
	CHECK(cfg->menu_key == VK_F4 && cfg->act_key == VK_F5);
	std::ofstream(path) << R"({"act_key":114,"skins_rm":[123],"unknown":33,"font_size":160})";
	CHECK(cfg.load(module) && cfg->act_key == 114 && cfg->skins_rm.contains(123));
	CHECK(cfg->font_size == 100.f && cfg->wallhack_boxes);
	cfg->wallhack_bars = cfg->wallhack_lines = cfg->wallhack_bones = false;
	cfg->wallhack_nametags = cfg->wallhack_boxes = false;
	cfg->act = cfg->menu = true;
	cfg->font_size = 27.5f;
	CHECK(cfg.save() && cfg.load(module));
	CHECK(!cfg->menu && !cfg->act && !cfg->wallhack_boxes && !cfg->wallhack_nametags);
	CHECK(!cfg->wallhack_bars && !cfg->wallhack_lines && !cfg->wallhack_bones && cfg->font_size == 27.5f);
	CHECK(nlohmann::json::parse(std::ifstream(path)).at("unknown") == 33);
	std::ofstream(path) << "{broken";
	CHECK(!cfg.load(module) && !cfg.save() && cfg->font_size == 16.f);
	std::string contents;
	std::ifstream(path) >> contents;
	CHECK(contents == "{broken");
	fs::remove(path);
}

void check_controls(surface &gpu, const fs::path &module) {
	auto overlay = std::make_unique<overlay_plugin>();
	CHECK(overlay->init(module));
	auto &cfg = config::instance();
	auto draw = [&](unsigned slot, unsigned id) {
		return overlay->draw(slot, id, gpu.device.Get(), gpu.context.Get(), gpu.target.Get(), gpu.w, gpu.h, nullptr, 1.f);
	};
	overlay->prepare(0, 2, nullptr, nullptr);
	CHECK(!draw(0, 2));
	overlay->key(WM_KEYUP, VK_F4);
	CHECK(cfg->menu);
	overlay->prepare(1, 3, nullptr, nullptr);
	overlay->key(WM_KEYUP, VK_F4);
	overlay->prepare(2, 4, nullptr, nullptr);
	CHECK(!draw(1, 4) && !draw(4, 3) && !draw(2, 4));
	CHECK(draw(1, 3) && draw(1, 3));
	CHECK(gpu.pixel(gpu.w - 1, gpu.h - 1) == 0xFFFF9500u);
	CHECK(!ImGui::GetIO().IniFilename && !ImGui::GetIO().LogFilename);
	ComPtr<ID3D11RenderTargetView> bound;
	gpu.context->OMGetRenderTargets(1, &bound, nullptr);
	CHECK(!bound);
	gpu.resize(1024, 720);
	CHECK(draw(1, 3));
	CHECK(gpu.pixel(1023, 719) == 0xFFFF9500u && gpu.pixel(639, 479) == 0);

	overlay->key(WM_KEYUP, VK_F5);
	CHECK(overlay->hide_tags());
	overlay->key(WM_KEYUP, VK_F4);
	CHECK(overlay->key(WM_KEYDOWN, VK_RETURN) && !overlay->hide_tags());
	CHECK(overlay->key(WM_KEYDOWN, VK_UP) && overlay->key(WM_KEYDOWN, VK_RIGHT));
	CHECK(cfg->font_size == 16.f);
	CHECK(overlay->key(WM_KEYDOWN, VK_RETURN) && cfg->font_size == 17.f);
	overlay->prepare(3, 5, nullptr, nullptr);
	CHECK(draw(3, 5));
	CHECK(ImGui::GetIO().Fonts->Fonts.Size == 2);
	CHECK(overlay->key(WM_KEYDOWN, VK_RIGHT) && overlay->key(WM_KEYDOWN, VK_RETURN));
	overlay->prepare(0, 6, nullptr, nullptr);
	CHECK(draw(0, 6) && ImGui::GetIO().Fonts->Fonts.Size == 2);
	overlay->key(WM_KEYDOWN, VK_F8);
	overlay->prepare(2, 7, nullptr, nullptr);
	CHECK(!draw(2, 7));
	overlay->key(WM_KEYUP, VK_F8);
	overlay->prepare(2, 8, nullptr, nullptr);
	overlay->prepare(1, 9, nullptr, nullptr);
	CHECK(draw(1, 9));
	overlay->shutdown();
	CHECK(!ImGui::GetCurrentContext());
	CHECK(cfg.load(module) && !cfg->disable_samp_nametags && cfg->font_size == 18.f);
}

void check_projection(surface &gpu) {
	gpu.resize(640, 480);
	auto frame = std::make_unique<overlay_frame>();
	frame->settings.act = true;
	frame->view[0] = frame->view[5] = frame->view[10] = frame->view[15] = 1.f;
	frame->projection[0] = frame->projection[5] = frame->projection[11] = 1.f;
	frame->count = 1;
	auto &player = frame->players[0];
	for (auto &point : player.positions) point = {0, 0, 4};
	player.health = 100.f;
	player.armour = 50.f;
	player.tint = player.name_color = 0xFFFFFFFFu;
	std::snprintf(player.label, sizeof(player.label), "Test[1]");
	frame->local = {0.f, -1.f, 4.f};
	renderer r;
	auto show = [&](surface &s, const float *view) {
		return r.draw(*frame, s.device.Get(), s.context.Get(), s.target.Get(), s.w, s.h, view, 1.f);
	};
	CHECK(show(gpu, nullptr));
	CHECK(gpu.pixel(280, 197) == 0xFF0000FFu && gpu.pixel(280, 205) == 0xFFF0F0F0u);
	float live[16]{};
	std::copy_n(frame->view, 16, live);
	live[12] = 1.f;
	gpu.clear();
	CHECK(show(gpu, live));
	CHECK(gpu.pixel(280, 197) == 0 && gpu.pixel(360, 197) == 0xFF0000FFu);
	surface other(640, 480);
	CHECK(show(other, nullptr) && other.pixel(280, 197) == 0xFF0000FFu);
	for (auto &point : player.positions) point.z = -4.f;
	CHECK(!show(other, nullptr));
	r.shutdown();
	r.shutdown();
}

int main(int argc, char **argv) {
	CHECK(argc == 2);
	check_export(argv[1]);
	const auto root = fs::current_path() / ("case-" + std::to_string(GetCurrentProcessId()));
	CHECK(fs::create_directory(root));
	fs::current_path(root);
	const auto module = root / L"Плагин с пробелами.asi";
	const auto path = root / L"Плагин с пробелами.json";
	check_config(module, path);
	surface gpu(640, 480);
	check_controls(gpu, module);
	check_projection(gpu);
	CHECK(fs::remove(path) && fs::is_empty(root));
	fs::current_path(root.parent_path());
	CHECK(fs::remove(root));
	std::puts("ASI export, JSON, menu, slot replay, DX11 WARP pixels, resize, camera and new device PASS");
}
