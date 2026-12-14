// Everything in the menu that is set to an amount, from 0 upwards.
#pragma once

struct Level
{
	const char *label;   // in the menu
	const char *savedAs;
	int amount;
	int highest = 100;
	int step = 10; // for each press
	const char *unit = "%";
};

namespace levels {

inline Level laserVolume = {"LASER VOLUME", "LaserVolume", 60};
inline Level bikeView = {"BIKE VIEW ANGLE", "BikeViewAngle", 12, 45, 1, ""}; // in degrees: 0 is the game's own

} // namespace levels

// Puts them back as they were left when the game was last played.
void load_levels();

// Changes one by this much, as far as it goes, and saves it.
void change(Level &which, int by);
