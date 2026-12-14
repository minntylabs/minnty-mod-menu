// Everything in the menu that is one of several named choices.
#pragma once

#include <iterator>

struct Choice
{
	const char *label;   // in the menu
	const char *savedAs;
	const char *const *names;
	int count;
	int chosen; // from 0
};

namespace choices {

// How each looks is in laser_colour.cpp.
inline constexpr const char *kLaserColours[] = {
	"ORANGE", "RED", "YELLOW", "GREEN", "SKY BLUE", "BLUE", "PURPLE", "PINK", "WHITE",
};
inline Choice laserColour = {"LASER COLOUR", "LaserColour", kLaserColours, static_cast<int>(std::size(kLaserColours)), 0};

} // namespace choices

// Puts them back as they were left when the game was last played.
void load_choices();

// Goes this many further on, around from the last to the first, and saves it.
void change(Choice &which, int by);
