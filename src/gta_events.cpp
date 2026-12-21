#include "gta_events.hpp"
#include <windows.h>
#include <Events.h>

namespace {
void draw_hud() {
	// RenderWare's GetD3DDevice() in Plugin-SDK, common to both 1.0 US executables.
	auto *device = *reinterpret_cast<IDirect3DDevice9 *const *>(0xC97C28);
	if (device) UltraWH_Present(device);
}
}

void gta_events::subscribe() {
	// Other hosts (tools and test runners) must not enter the game's SDK.
	const auto exe = GetModuleHandleW(nullptr);
	if (exe != GetModuleHandleW(L"gta_sa.exe") || reinterpret_cast<uintptr_t>(exe) != 0x400000) return;
	const auto version = plugin::GetGameVersion();
	if (version != GAME_10US_COMPACT && version != GAME_10US_HOODLUM) return;

	plugin::Events::drawAfterFadeEvent += draw_hud;
	plugin::Events::d3dLostEvent.before += UltraWH_DeviceLost;
	plugin::Events::shutdownRwEvent.before += UltraWH_Close;
}
