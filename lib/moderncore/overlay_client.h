// Copyright (c) 2026 Softik Inquisitor (https://t.me/softik_inquisitor). SPDX-License-Identifier: CC-BY-NC-SA-4.0 (see LICENSE).
#pragma once
#include <stdint.h>
#include <windows.h>

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;

namespace mc {

// Export as C data named ModernCoreOverlayV1. Pointers are borrowed for one call.
// Prepare owns a free slot on SimThread. Draw can replay it until the presenter releases it.
struct OverlayClientV1 {
	static constexpr uint32_t kSlots = 4;
	uint32_t size;
	void (__cdecl *prepare)(uint32_t slot, uint64_t frameId, const float *view, const float *projection);
	bool (__cdecl *draw)(uint32_t slot, uint64_t frameId, ID3D11Device *, ID3D11DeviceContext *,
	                     ID3D11RenderTargetView *, uint32_t w, uint32_t h, const float *liveView, float projectionScale);
	bool (__cdecl *key)(UINT msg, WPARAM key);
	bool (__cdecl *hidePlayerTags)();
	void (__cdecl *shutdown)();
};

} // namespace mc
