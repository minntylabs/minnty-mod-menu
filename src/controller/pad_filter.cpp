#include "controller/pad_filter.h"

#include "menu/keyboard.h"

#include <xinput.h>

namespace {

constexpr int kVolumeStep = 5;
constexpr ULONGLONG kVolumeRepeatAfter = 400, kVolumeRepeatEvery = 120;

// The game opens its pause menu when Start is let go. It is told of Start only
// then, with a short press, as until then it may be part of a combination.
constexpr ULONGLONG kStartTap = 100;

constexpr WORD kVolumeButtons = XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN;
constexpr WORD kWithStart = XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_DPAD_RIGHT | kVolumeButtons;

// With Start, A asks for a preview, but only in the menu: otherwise it is the game's.
bool used_with_start(WORD button, bool menuOpen)
{
	return (button & kWithStart) || (menuOpen && button == XINPUT_GAMEPAD_A);
}

Key menu_key(WORD button)
{
	switch (button)
	{
	case XINPUT_GAMEPAD_DPAD_UP: return Key::Up;
	case XINPUT_GAMEPAD_DPAD_DOWN: return Key::Down;
	case XINPUT_GAMEPAD_DPAD_LEFT: return Key::Left;
	case XINPUT_GAMEPAD_DPAD_RIGHT: return Key::Right;
	case XINPUT_GAMEPAD_A: return Key::Select;
	case XINPUT_GAMEPAD_B: return Key::BackOrClose;
	default: return Key::Count;
	}
}

} // namespace

WORD PadFilter::filter(WORD buttons, bool menuOpen, ULONGLONG now, const PadActions &actions)
{
	const WORD pressed = buttons & ~before, released = before & ~buttons;
	before = buttons;

	if (pressed & XINPUT_GAMEPAD_START) startUsed = menuOpen;
	if ((released & XINPUT_GAMEPAD_START) && !startUsed) startTapEnds = now + kStartTap;

	for (int bit = 0; bit < 16; bit++)
	{
		const WORD button = static_cast<WORD>(1 << bit);
		if (button == XINPUT_GAMEPAD_START) continue;
		if (pressed & button)
		{
			const bool withStart = (buttons & XINPUT_GAMEPAD_START) && used_with_start(button, menuOpen);
			if (withStart || menuOpen) taken |= button;
			if (withStart)
				press_with_start(button, now, actions);
			else if (menuOpen && menu_key(button) != Key::Count)
			{
				workingMenu |= button;
				set_key(menu_key(button), true);
			}
		}
		else if (released & button)
		{
			if (workingMenu & button) set_key(menu_key(button), false);
			workingMenu &= ~button;
			taken &= ~button;
			if (button & kVolumeButtons) volumeChange = 0;
		}
	}
	repeat_volume(now, actions);

	WORD seen = buttons & ~taken & ~XINPUT_GAMEPAD_START;
	if (now < startTapEnds) seen |= XINPUT_GAMEPAD_START;
	return seen;
}

void PadFilter::press_with_start(WORD button, ULONGLONG now, const PadActions &actions)
{
	startUsed = true;
	if (button == XINPUT_GAMEPAD_BACK)
		actions.toggleMenu();
	else if (button == XINPUT_GAMEPAD_DPAD_RIGHT)
		actions.skipTrack();
	else if (button == XINPUT_GAMEPAD_A)
	{
		set_key(Key::Preview, true);
		set_key(Key::Preview, false);
	}
	else
	{
		volumeChange = button == XINPUT_GAMEPAD_DPAD_UP ? kVolumeStep : -kVolumeStep;
		nextVolumeChange = now + kVolumeRepeatAfter;
		actions.changeVolume(volumeChange);
	}
}

void PadFilter::repeat_volume(ULONGLONG now, const PadActions &actions)
{
	if (!volumeChange || now < nextVolumeChange) return;
	nextVolumeChange = now + kVolumeRepeatEvery;
	actions.changeVolume(volumeChange);
}
