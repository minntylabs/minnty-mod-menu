#include "core/game_code.h"

#include <cstring>

#include <windows.h>

namespace {

constexpr DWORD kExecutable = PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
constexpr int kCallLength = 5; // E8 (or E9 for a jump), then how far away the target is from the next instruction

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

uint8_t *add_code_near(const uint8_t *nearby, const std::vector<uint8_t> &code)
{
	constexpr uintptr_t kStep = 0x10000, kReach = 0x7FF00000; // just under 2 GB
	const uintptr_t middle = reinterpret_cast<uintptr_t>(nearby) & ~(kStep - 1);
	for (uintptr_t away = kStep; away < kReach; away += kStep)
		for (uintptr_t address : {middle + away, middle - away})
		{
			void *room = VirtualAlloc(reinterpret_cast<void *>(address), code.size(), MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
			if (!room) continue;
			std::memcpy(room, code.data(), code.size());
			FlushInstructionCache(GetCurrentProcess(), room, code.size());
			return static_cast<uint8_t *>(room);
		}
	return nullptr;
}

uint8_t *called_by(const uint8_t *call)
{
	int32_t distance;
	std::memcpy(&distance, call + 1, sizeof distance);
	return const_cast<uint8_t *>(call) + kCallLength + distance;
}

bool redirect_call(uint8_t *call, const uint8_t *target)
{
	const auto distance = static_cast<LONG>(target - (call + kCallLength));
	DWORD protection;
	if (!VirtualProtect(call + 1, sizeof distance, PAGE_EXECUTE_READWRITE, &protection)) return false;
	InterlockedExchange(reinterpret_cast<volatile LONG *>(call + 1), distance); // all at once
	VirtualProtect(call + 1, sizeof distance, protection, &protection);
	FlushInstructionCache(GetCurrentProcess(), call, kCallLength);
	return true;
}

bool jump_instead(uint8_t *at, const uint8_t *target)
{
	const auto offset = reinterpret_cast<uintptr_t>(at) % sizeof(LONG64);
	if (offset + kCallLength > sizeof(LONG64)) return false;
	uint8_t *group = at - offset;
	uint8_t bytes[sizeof(LONG64)];
	std::memcpy(bytes, group, sizeof bytes);
	const auto distance = static_cast<int32_t>(target - (at + kCallLength));
	bytes[offset] = 0xE9;
	std::memcpy(bytes + offset + 1, &distance, sizeof distance);
	LONG64 changed;
	std::memcpy(&changed, bytes, sizeof changed);

	DWORD protection;
	if (!VirtualProtect(group, sizeof changed, PAGE_EXECUTE_READWRITE, &protection)) return false;
	InterlockedExchange64(reinterpret_cast<volatile LONG64 *>(group), changed);
	VirtualProtect(group, sizeof changed, protection, &protection);
	FlushInstructionCache(GetCurrentProcess(), group, sizeof changed);
	return true;
}
