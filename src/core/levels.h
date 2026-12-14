// Everything in the menu that is set to an amount, from 0 to 100 percent.
#pragma once

struct Level
{
	const char *label;   // in the menu
	const char *savedAs;
	int percent;
};

namespace levels {

inline Level laserVolume = {"LASER VOLUME", "LaserVolume", 60};

} // namespace levels

// Puts them back as they were left when the game was last played.
void load_levels();

// Changes one by this many percent, as far as it goes, and saves it.
void change(Level &which, int by);
