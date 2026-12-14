#include "menu/keyboard.h"

#include <atomic>

namespace {

constexpr DWORD kRepeatAfter = 400, kRepeatEvery = 70;
constexpr int kKeyCount = static_cast<int>(Key::Count);

struct KeyState
{
	std::atomic<bool> down{false};
	std::atomic<unsigned> presses{0};
	// The rest is only used by the script's own thread.
	unsigned answered = 0;
	DWORD nextRepeat = 0;
} states[kKeyCount];

KeyState &state_of(Key key)
{
	return states[static_cast<int>(key)];
}

Key key_for(DWORD code)
{
	switch (code)
	{
	case VK_F4: return Key::Open;
	case VK_F9: return Key::Close;
	case VK_NUMPAD8: return Key::Up;
	case VK_NUMPAD2: return Key::Down;
	case VK_NUMPAD4: return Key::Left;
	case VK_NUMPAD6: return Key::Right;
	case VK_NUMPAD5: return Key::Select;
	case VK_NUMPAD9: return Key::Preview;
	case VK_NUMPAD0:
	case VK_BACK: return Key::Back;
	default: return Key::Count;
	}
}

// Windows doesn't report a key let go while another program is in front.
bool game_in_front()
{
	DWORD process = 0;
	GetWindowThreadProcessId(GetForegroundWindow(), &process);
	return process == GetCurrentProcessId();
}

} // namespace

void on_key(DWORD code, WORD, BYTE, BOOL, BOOL withAlt, BOOL wasDown, BOOL isUp)
{
	Key key = key_for(code);
	if (key == Key::Count || (key == Key::Open && withAlt)) return; // Alt+F4 closes the game
	if (isUp || !wasDown) set_key(key, !isUp);
}

void set_key(Key key, bool down)
{
	KeyState &state = state_of(key);
	state.down = down;
	if (down) state.presses++;
}

bool pressed(Key key)
{
	KeyState &state = state_of(key);
	if (state.presses == state.answered) return false;
	state.answered++; // one at a time, so that quick presses all count
	state.nextRepeat = GetTickCount() + kRepeatAfter;
	return true;
}

bool pressed_or_repeating(Key key)
{
	if (pressed(key)) return true;
	KeyState &state = state_of(key);
	if (!state.down || GetTickCount() < state.nextRepeat) return false;
	if (!game_in_front())
	{
		state.down = false;
		return false;
	}
	state.nextRepeat = GetTickCount() + kRepeatEvery;
	return true;
}

void forget_presses()
{
	for (KeyState &state : states) state.answered = state.presses;
}
