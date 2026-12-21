#include "gta_events.hpp"
#include "plugin.hpp"
#include "samp/base.hpp"
#include "samp/lib.hpp"
#include <commctrl.h>

namespace {
HMODULE module = nullptr;
overlay_plugin overlay;
enum class route { idle, native, game };
route active = route::idle;
HWND window = nullptr;
IDirect3DDevice9 *window_device = nullptr;

LRESULT CALLBACK on_message(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
	if (msg == WM_NCDESTROY) {
		RemoveWindowSubclass(hwnd, on_message, id);
		window = nullptr;
		window_device = nullptr;
	} else if (active == route::game && (msg == WM_KEYUP || msg == WM_KEYDOWN || msg == WM_KILLFOCUS)) {
		if (overlay.key(msg, w)) return 0;
	}
	return DefSubclassProc(hwnd, msg, w, l);
}

void detach_input() {
	if (window) RemoveWindowSubclass(window, on_message, 1);
	window = nullptr;
	window_device = nullptr;
}

void attach_input(IDirect3DDevice9 *device) {
	if (window_device == device) return;
	D3DDEVICE_CREATION_PARAMETERS params{};
	if (FAILED(device->GetCreationParameters(&params))) return;
	const auto hwnd = params.hFocusWindow ? params.hFocusWindow : GetActiveWindow();
	if (!hwnd || GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) return;
	detach_input();
	if (SetWindowSubclass(hwnd, on_message, 1, 0)) {
		window = hwnd;
		window_device = device;
	}
}

bool start(route requested) {
	if (active != route::idle) return active == requested;
	std::wstring path(32768, L'\0');
	const DWORD len = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
	if (!len || len >= path.size()) return false;
	path.resize(len);
	if (!overlay.init(path)) return false;
	active = requested;
	return true;
}

void prepare(std::uint32_t slot, std::uint64_t id, const float *view, const float *projection) {
	if (active == route::game || !samp::refresh() || !start(route::native)) return;
	overlay.prepare(slot, id, view, projection);
}

bool draw(std::uint32_t slot, std::uint64_t id, ID3D11Device *device, ID3D11DeviceContext *context,
          ID3D11RenderTargetView *target, UINT width, UINT height, const float *live, float scale) {
	return active == route::native && overlay.draw(slot, id, device, context, target, width, height, live, scale);
}

bool key(UINT message, WPARAM code) { return active == route::native && overlay.key(message, code); }
bool hide_tags() { return active == route::native && overlay.hide_tags(); }
void shutdown() {
	if (active != route::native) return;
	overlay.shutdown();
	active = route::idle;
}
}

extern "C" __declspec(dllexport) const mc::OverlayClientV1 ModernCoreOverlayV1 = {
	sizeof(mc::OverlayClientV1), prepare, draw, key, hide_tags, shutdown
};

// The stock renderer receives HUD commands through the game's RenderWare device.
int __cdecl UltraWH_Present(IDirect3DDevice9 *device) {
	if (!device || !start(route::game)) return -1;
	attach_input(device);
	const bool supported = samp::refresh();
	samp::sync_nametags(supported && overlay.hide_tags());
	const bool submitted = overlay.present_proxy(device, supported);
	const auto &cfg = config::instance();
	return (cfg->menu ? 1 : 0) | (cfg->act ? 2 : 0) | (supported && overlay.hide_tags() ? 4 : 0) |
	       (submitted ? 8 : 0) | (static_cast<int>(samp::ver()) << 4);
}

void __cdecl UltraWH_DeviceLost() {
	if (active != route::game) return;
	window_device = nullptr;
	overlay.release_device();
}

void __cdecl UltraWH_Close() {
	if (active != route::game) return;
	detach_input();
	(void)samp::refresh();
	samp::sync_nametags(false);
	overlay.shutdown();
	active = route::idle;
}

BOOL APIENTRY DllMain(HMODULE instance, DWORD reason, LPVOID) {
	if (reason == DLL_PROCESS_ATTACH) {
		module = instance;
		gta_events::subscribe();
	}
	return TRUE;
}
