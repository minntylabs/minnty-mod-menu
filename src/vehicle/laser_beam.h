// How a laser beam looks.
#pragma once

#include "core/natives.h"

struct LaserBeam
{
	int number; // 0 or 1, so that a vehicle's two beams don't ripple alike
	Vector3 start, end;
	bool landed; // on something, rather than only reaching the end of its range
};

// Draws it for one frame.
void draw_laser_beam(const LaserBeam &beam);
