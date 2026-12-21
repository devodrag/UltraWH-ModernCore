#include "lib.hpp"
#include <windows.h>

namespace {
std::uintptr_t address = 0;
enum samp::ver version = samp::ver::unknown;
}

bool samp::refresh() {
	const auto current = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(L"samp.dll"));
	if (address != current) {
		address = current;
		version = ver::unknown;
		if (address) {
			const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(address);
			if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 0x1000) return false;
			const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(address + dos->e_lfanew);
			if (nt->Signature == IMAGE_NT_SIGNATURE)
				version = version_from_entry(nt->OptionalHeader.AddressOfEntryPoint);
		}
	}
	return version != ver::unknown;
}

std::uintptr_t samp::lib() { return address; }
enum samp::ver samp::ver() { return version; }
