#include "repairs/startup_freeze.h"

#include "core/game_code.h"
#include "core/log.h"
#include "core/machine_code.h"

#include <atomic>

#include <windows.h>
#include <d3d12.h>

// To wait for the graphics card to reach a point in its work, the game asks for an event
// to be set then, and waits for that event for ever. But its threads can be given the same
// event. If two wait for the same point at once, the event may wake only one of them, and
// the other then waits for something that has already happened. During the startup video
// that thread holds a lock that the main thread needs, so the game freezes.
//
// Found in a frozen game: it was waiting for point 132 when the graphics card had reached
// 134, and setting the event by hand unfroze it. The end of the game's function:
//
//     mov  rcx, [rdi + 16]            ; the fence, which knows the point reached
//     lea  rax, [events]
//     mov  rdi, [rax + rdx * 8]
//     mov  rax, [rcx]
//     mov  rdx, rsi                   ; the point to wait for
//     mov  r8, rdi
//     call [rax + 72]                 ; SetEventOnCompletion
//     test eax, eax
//     jns  wait
//     ...                             ; failed: deals with a lost graphics card
//     wait: WaitForSingleObject(event, 50), again and again until it succeeds
//     done: ...
//
// Its first instruction now jumps to `wait_for_graphics_card`, which also asks the fence.

namespace {

constexpr int kAny = kAnyByte;
const std::vector<int> kWaitForFence = {
	0x48, 0x8B, 0x4F, 0x10,
	0x48, 0x8D, 0x05, kAny, kAny, kAny, kAny,
	0x48, 0x8B, 0x3C, 0xD0,
	0x48, 0x8B, 0x01,
	0x48, 0x89, 0xF2,
	0x49, 0x89, 0xF8,
	0xFF, 0x50, 0x48,
	0x85, 0xC0,
	0x79, 0x1C,
	0x8D, 0x88, 0xFB, 0xFF, 0x85, 0x77,
	0x83, 0xF9, 0x1B,
	0x77, 0x11,
	0xBA, 0x07, 0x00, 0x00, 0x08,
	0x0F, 0xA3, 0xCA,
	0x73, 0x07,
	0x89, 0xC1,
	0xE8, kAny, kAny, kAny, kAny,
	0x48, 0x8B, 0x35, kAny, kAny, kAny, kAny,
	0x66, 0x66, 0x66, 0x66, 0x66, 0x2E, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x48, 0x89, 0xF9,
	0xBA, 0x32, 0x00, 0x00, 0x00,
	0xFF, 0xD6,
	0x85, 0xC0,
	0x75, 0xF2,
};
constexpr int kEventsOffset = 7, kAfterEventsOffset = 11, kFailed = 31;

constexpr DWORD kAskEvery = 50; // milliseconds, as in the game
constexpr int kMostNotes = 20;

std::atomic<int> rescues{0};

void note_rescue()
{
	const int count = ++rescues;
	if (count <= kMostNotes) write_log("Startup freeze repair: the game missed a signal from the graphics card, and was set going again");
}

// Runs on the game's own threads.
HRESULT wait_for_graphics_card(ID3D12Fence *fence, UINT64 point, HANDLE event)
{
	const HRESULT result = fence->SetEventOnCompletion(point, event);
	if (FAILED(result)) return result;
	// The event alone isn't trusted, as it may have been set for another thread.
	while (fence->GetCompletedValue() < point)
	{
		if (WaitForSingleObject(event, kAskEvery) == WAIT_OBJECT_0) continue;
		const bool missed = fence->GetCompletedValue() >= point && WaitForSingleObject(event, 0) != WAIT_OBJECT_0;
		if (missed) note_rescue();
	}
	return result;
}

std::vector<uint8_t> call_our_wait(const uint8_t *events, const uint8_t *failed, const uint8_t *done)
{
	return MachineCode()
		.add({0x48, 0x8B, 0x4F, 0x10})          // mov rcx, [rdi + 16]
		.add({0x48, 0xB8}).add_address(events)  // mov rax, events
		.add({0x48, 0x8B, 0x3C, 0xD0})          // mov rdi, [rax + rdx * 8]
		.add({0x48, 0x89, 0xF2})                // mov rdx, rsi
		.add({0x49, 0x89, 0xF8})                // mov r8, rdi
		.add({0x48, 0xB8}).add_address(reinterpret_cast<const void *>(&wait_for_graphics_card)) // mov rax, ...
		.add({0xFF, 0xD0})                      // call rax
		.add({0x85, 0xC0})                      // test eax, eax
		.add({0x78, 0x0C})                      // js failed
		.add({0x48, 0xB9}).add_address(done)    // mov rcx, done
		.add({0xFF, 0xE1})                      // jmp rcx
		.add({0x48, 0xB9}).add_address(failed)  // failed: mov rcx, the game's own handling
		.add({0xFF, 0xE1})                      // jmp rcx
		.all();
}

bool repair()
{
	uint8_t *start = find_game_code(kWaitForFence);
	if (!start) return false;
	int32_t distance;
	std::memcpy(&distance, start + kEventsOffset, sizeof distance);
	const uint8_t *events = start + kAfterEventsOffset + distance;
	uint8_t *replacement = add_code_near(start, call_our_wait(events, start + kFailed, start + kWaitForFence.size()));
	return replacement && jump_instead(start, replacement);
}

} // namespace

// If a game update has changed the code, it is left as it is.
void repair_startup_freeze()
{
	write_log(repair() ? "Startup freeze repair: ready" : "Startup freeze repair: doesn't fit this game version, so not in use");
}
