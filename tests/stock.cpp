// Exercise the ASI, its Win32 input handler and the unmodified ModernCore renderer.
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <wrl/client.h>
#include "gfx/d3d11_device9.h"

using namespace mc::gfx;
using Microsoft::WRL::ComPtr;
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #test); std::exit(1); } } while (false)

// Mirror the offscreen fixture in ModernCore's tests. Only the test window receives input.
struct Fixture {
	friend FrameCmdBuffer *&commands(Fixture, ProxyD3D11Device9 &);
	friend ID3D11Device *&graphics(Fixture, ProxyD3D11Device9 &);
};
template<auto buffer, auto presenter, auto device> struct FixtureAccess {
	friend FrameCmdBuffer *&commands(Fixture, ProxyD3D11Device9 &p) { return p.*buffer; }
	friend ID3D11Device *&graphics(Fixture, ProxyD3D11Device9 &p) { return (p.*presenter).*device; }
};
template struct FixtureAccess<&ProxyD3D11Device9::m_curCmd, &ProxyD3D11Device9::m_presenter, &D3D11Presenter::m_dev>;

template<class Fn> Fn load_symbol(HMODULE lib, const char *name) {
	auto symbol = GetProcAddress(lib, name);
	CHECK(symbol);
	return reinterpret_cast<Fn>(reinterpret_cast<void *>(symbol));
}

int main() {
	auto window = CreateWindowExW(0, L"STATIC", L"UltraWH test", WS_POPUP, 0, 0, 640, 480,
	                              nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	CHECK(window);
	auto asi = LoadLibraryW(L"ultrawh.asi");
	CHECK(asi && !GetModuleHandleW(L"lua51.dll"));
	auto present = load_symbol<int (__cdecl *)(IDirect3DDevice9 *)>(asi, "UltraWH_Present");
	auto lost = load_symbol<void (__cdecl *)()>(asi, "UltraWH_DeviceLost");
	auto close = load_symbol<void (__cdecl *)()>(asi, "UltraWH_Close");

	ComPtr<ID3D11Device> gpu;
	ComPtr<ID3D11DeviceContext> ctx;
	CHECK(SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
	                                  &gpu, nullptr, &ctx)));
	auto *dev = new ProxyD3D11Device9(nullptr, window, {}, 0, D3DDEVTYPE_HAL, D3DCREATE_MULTITHREADED);
	auto commands1 = std::make_unique<FrameCmdBuffer>();
	commands1->Reset(1);
	commands(Fixture{}, *dev) = commands1.get();
	graphics(Fixture{}, *dev) = gpu.Get();
	ComPtr<IDirect3DSurface9> target;
	CHECK(SUCCEEDED(dev->CreateRenderTarget(640, 480, D3DFMT_A8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &target, nullptr)));
	CHECK(SUCCEEDED(dev->SetRenderTarget(0, target.Get())));
	D3DVIEWPORT9 vp{0, 0, 640, 480, 0.f, 1.f};
	CHECK(SUCCEEDED(dev->SetViewport(&vp)));
	CHECK(SUCCEEDED(dev->Clear(0, nullptr, D3DCLEAR_TARGET, 0xFF112233, 1, 0)));

	CHECK(present(nullptr) == -1);
	CHECK(present(dev) == 0);
	SendMessageW(window, WM_KEYDOWN, VK_F4, 0);
	CHECK(present(dev) == 0);
	SendMessageW(window, WM_KEYUP, VK_F4, 0);
	SendMessageW(window, WM_KEYDOWN, VK_UP, 0);
	SendMessageW(window, WM_KEYUP, VK_F5, 0);
	CHECK(present(dev) == (1 | 2 | 8));

	auto exec = std::make_unique<D3D11Executor>();
	CHECK(exec->Init(gpu.Get(), ctx.Get()));
	exec->ExecuteIsolatedOffscreen(*commands1, nullptr);
	auto *tex = static_cast<D11Surface9 *>(target.Get())->D3DTex();
	D3D11_TEXTURE2D_DESC desc{};
	tex->GetDesc(&desc);
	desc.BindFlags = desc.MiscFlags = 0;
	desc.Usage = D3D11_USAGE_STAGING;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	ComPtr<ID3D11Texture2D> staging;
	CHECK(SUCCEEDED(gpu->CreateTexture2D(&desc, nullptr, &staging)));
	ctx->CopyResource(staging.Get(), tex);
	D3D11_MAPPED_SUBRESOURCE map{};
	CHECK(SUCCEEDED(ctx->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &map)));
	auto pixel = [&](unsigned x, unsigned y) {
		return reinterpret_cast<const DWORD *>(static_cast<const BYTE *>(map.pData) + y * map.RowPitch)[x];
	};
	const DWORD background = pixel(0, 0), border = pixel(639, 479);
	std::printf("DX11 WARP background=%08lX menu=%08lX\n", background, border);
	CHECK((background & 0xFFFFFF) == 0x112233 && (border & 0xFFFFFF) == 0x0095FF);
	ctx->Unmap(staging.Get(), 0);
	lost();
	CHECK(present(dev) == (1 | 2 | 8));
	SendMessageW(window, WM_KEYUP, VK_F4, 0);
	CHECK(present(dev) == 2);
	SendMessageW(window, WM_KEYUP, VK_F5, 0);
	CHECK(present(dev) == 0);
	close();
	CHECK(FreeLibrary(asi));
	CHECK(DestroyWindow(window));
	exec->Shutdown();
	commands1->ReleaseRetained();
	commands(Fixture{}, *dev) = nullptr;
	graphics(Fixture{}, *dev) = nullptr;
	target.Reset();
	dev->Release();
	std::puts("Standalone ASI, Win32 F4/F5, stock ModernCore, D3D11 and reset PASS");
}
