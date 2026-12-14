// The orange light that the laser casts on its surroundings.
#pragma once

#include "laser/laser_beam.h"

#include <vector>

// Lights them for one frame: along the beams, where they land, and the vehicle
// they come from. There must be at least one beam.
void cast_laser_light(Vehicle vehicle, const std::vector<LaserBeam> &beams);
