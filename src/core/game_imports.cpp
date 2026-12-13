#include "core/game_imports.h"

#include <cstdint>

namespace {

// The game's list of the functions it uses from a DLL, or null.
const IMAGE_IMPORT_DESCRIPTOR *imports_from(uint8_t *game, const char *dll)
{
	auto *header = reinterpret_cast<IMAGE_DOS_HEADER *>(game);
	auto *details = reinterpret_cast<IMAGE_NT_HEADERS *>(game + header->e_lfanew);
	const DWORD imports = details->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
	if (!imports) return nullptr;
	for (auto *each = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR *>(game + imports); each->Name; each++)
		if (lstrcmpiA(reinterpret_cast<const char *>(game + each->Name), dll) == 0) return each;
	return nullptr;
}

} // namespace

void *replace_game_import(const char *dll, WORD number, void *replacement)
{
	auto *game = reinterpret_cast<uint8_t *>(GetModuleHandleA(nullptr));
	const IMAGE_IMPORT_DESCRIPTOR *imports = imports_from(game, dll);
	if (!imports || !imports->OriginalFirstThunk) return nullptr;

	auto *wanted = reinterpret_cast<IMAGE_THUNK_DATA *>(game + imports->OriginalFirstThunk);
	auto *address = reinterpret_cast<IMAGE_THUNK_DATA *>(game + imports->FirstThunk);
	for (; wanted->u1.AddressOfData; wanted++, address++)
	{
		if (!IMAGE_SNAP_BY_ORDINAL(wanted->u1.Ordinal) || IMAGE_ORDINAL(wanted->u1.Ordinal) != number) continue;
		void **slot = reinterpret_cast<void **>(&address->u1.Function);
		DWORD protection;
		if (!VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &protection)) return nullptr;
		void *before = InterlockedExchangePointer(slot, replacement);
		VirtualProtect(slot, sizeof *slot, protection, &protection);
		return before;
	}
	return nullptr;
}
