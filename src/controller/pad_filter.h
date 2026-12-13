// Decides what each press on the controller does: which the game sees, and which
// work the menu instead.
#pragma once

#include <windows.h>

// What the presses can ask for, besides the menu's keys.
struct PadActions
{
	void (*toggleMenu)();
	void (*skipTrack)();
	void (*changeVolume)(int percent);
};

class PadFilter
{
public:
	// Takes the buttons that are down, in XInput's terms, and returns those that the
	// game should see. `now` is in milliseconds.
	WORD filter(WORD buttons, bool menuOpen, ULONGLONG now, const PadActions &actions);

private:
	void press_with_start(WORD button, ULONGLONG now, const PadActions &actions);
	void repeat_volume(ULONGLONG now, const PadActions &actions);

	WORD before = 0;
	WORD taken = 0;         // held buttons kept from the game until they are let go
	WORD workingMenu = 0;   // those of them that are holding down one of the menu's keys
	bool startUsed = false; // Start was part of a combination, so isn't for the game
	ULONGLONG startTapEnds = 0;
	int volumeChange = 0;   // while its button is held
	ULONGLONG nextVolumeChange = 0;
};
