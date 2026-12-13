#include "core/game_code.h"

#include <windows.h>

namespace {

constexpr DWORD kExecutable = PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;

bool matches(const uint8_t *code, const std::vector<int> &pattern)
{
	for (size_t i = 0; i < pattern.size(); i++)
		if (pattern[i] != kAnyByte && code[i] != pattern[i]) return false;
	return true;
}

} // namespace

uint8_t *find_game_code(const std::vector<int> &pattern)
{
	auto *game = reinterpret_cast<uint8_t *>(GetModuleHandleA(nullptr));
	auto *header = reinterpret_cast<IMAGE_DOS_HEADER *>(game);
	auto *details = reinterpret_cast<IMAGE_NT_HEADERS *>(game + header->e_lfanew);
	uint8_t *const end = game + details->OptionalHeader.SizeOfImage;

	uint8_t *found = nullptr;
	MEMORY_BASIC_INFORMATION region;
	for (uint8_t *at = game; at < end && VirtualQuery(at, &region, sizeof region); at += region.RegionSize)
	{
		const bool readable = region.State == MEM_COMMIT && (region.Protect & kExecutable) && !(region.Protect & PAGE_GUARD);
		if (!readable) continue;
		for (size_t i = 0; i + pattern.size() <= region.RegionSize; i++)
		{
			if (!matches(at + i, pattern)) continue;
			if (found) return nullptr;
			found = at + i;
		}
	}
	return found;
}

bool change_game_code(uint8_t *at, uint8_t value)
{
	DWORD protection;
	if (!VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &protection)) return false;
	*static_cast<volatile uint8_t *>(at) = value;
	VirtualProtect(at, 1, protection, &protection);
	FlushInstructionCache(GetCurrentProcess(), at, 1);
	return true;
}
