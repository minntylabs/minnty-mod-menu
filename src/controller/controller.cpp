#include "controller/controller.h"

#include "controller/game_volume.h"
#include "controller/pad_filter.h"
#include "core/game_imports.h"
#include "core/settings.h"
#include "menu/keyboard.h"
#include "menu/message.h"
#include "vehicle/radio.h"

#include <xinput.h>

#include <atomic>
#include <string>

namespace {

constexpr char kXInput[] = "XINPUT1_4.dll";
constexpr WORD kGetState = 2, kSetState = 3;

using GetState = DWORD(WINAPI *)(DWORD, XINPUT_STATE *);

// The menu stands still while the game is paused or loading. If it hasn't run for
// this long, the buttons are the game's, even if it is open.
constexpr ULONGLONG kMenuStalledAfter = 500;

// Replaced below before the game can call our version
std::atomic<GetState> realGetState{nullptr};

std::atomic<bool> menuShowing{false};
std::atomic<ULONGLONG> menuLastRan{0};
std::atomic<bool> skipWanted{false};

struct Pad
{
	PadFilter filter;
	DWORD realPacket = 0, packet = 0;
	WORD seen = 0;
} pads[XUSER_MAX_COUNT];
SRWLOCK padsLock = SRWLOCK_INIT;

bool menu_running()
{
	return GetTickCount64() - menuLastRan < kMenuStalledAfter;
}

const PadActions kActions = {
	[] {
		if (!menu_running()) return;
		const Key key = menuShowing ? Key::Close : Key::Open;
		set_key(key, true);
		set_key(key, false);
	},
	[] { if (menu_running()) skipWanted = true; },
	change_game_volume,
};

DWORD WINAPI get_filtered_state(DWORD index, XINPUT_STATE *state)
{
	const DWORD result = realGetState.load()(index, state);
	if (index >= XUSER_MAX_COUNT || !state) return result;

	const bool connected = result == ERROR_SUCCESS;
	AcquireSRWLockExclusive(&padsLock);
	Pad &pad = pads[index];
	const WORD buttons = connected ? state->Gamepad.wButtons : 0; // let go of everything if it has gone
	const WORD seen = pad.filter.filter(buttons, menuShowing && menu_running(), GetTickCount64(), kActions);
	if (connected)
	{
		// This number tells the game that something has changed
		if (state->dwPacketNumber != pad.realPacket || seen != pad.seen) pad.packet++;
		pad.realPacket = state->dwPacketNumber;
		pad.seen = seen;
		state->dwPacketNumber = pad.packet;
		state->Gamepad.wButtons = seen;
	}
	ReleaseSRWLockExclusive(&padsLock);
	return result;
}

DWORD WINAPI ignore_vibration(DWORD, XINPUT_VIBRATION *)
{
	return ERROR_SUCCESS;
}

} // namespace

void start_controller()
{
	HMODULE xinput = GetModuleHandleA(kXInput);
	if (!xinput) return;
	realGetState = reinterpret_cast<GetState>(GetProcAddress(xinput, MAKEINTRESOURCEA(kGetState)));
	if (!realGetState) return;
	void *before = replace_game_import(kXInput, kGetState, reinterpret_cast<void *>(get_filtered_state));
	if (!before)
	{
		show_message("the controller can't open the menu in this game version");
		return;
	}
	realGetState = reinterpret_cast<GetState>(before); // another mod may have been there first
	if (!controller_vibration()) replace_game_import(kXInput, kSetState, reinterpret_cast<void *>(ignore_vibration));
}

void update_controller(bool menuOpen)
{
	menuShowing = menuOpen;
	menuLastRan = GetTickCount64();
	if (skipWanted.exchange(false)) skip_radio_track();

	const int volume = newly_set_volume();
	if (volume >= 0)
		show_message("game volume " + std::to_string(volume) + "%");
	else if (volume == kVolumeFailed)
		show_message("can't change the game's volume");
}
