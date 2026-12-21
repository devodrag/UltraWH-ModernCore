#pragma once

struct IDirect3DDevice9;

namespace gta_events {
	void subscribe();
}

extern "C" {
	__declspec(dllexport) int __cdecl UltraWH_Present(IDirect3DDevice9 *device);
	__declspec(dllexport) void __cdecl UltraWH_DeviceLost();
	__declspec(dllexport) void __cdecl UltraWH_Close();
}
