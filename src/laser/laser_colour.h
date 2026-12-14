// The colours that can be chosen for the laser in the menu.
#pragma once

struct Rgb
{
	int red, green, blue;
};

struct LaserLook
{
	Rgb edge, core; // of the beam
	Rgb light;      // cast on its surroundings
};

// The one chosen.
const LaserLook &laser_look();
