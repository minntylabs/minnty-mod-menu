// The light that the laser casts on its surroundings, in its own colour.
#pragma once

#include "laser/laser_beam.h"

#include <vector>

// Lights them for one frame: along the beams, and where they land. There must be
// at least one beam.
void cast_laser_light(const std::vector<LaserBeam> &beams);

// Lights up what the laser is fired from, for one frame.
void light_laser_source(const Vector3 &where);
