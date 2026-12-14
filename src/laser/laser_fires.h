// Fires that the laser starts on trees, bushes, dry plants and wood.
#pragma once

#include "core/line_test.h"

// Starts one where the laser meets something, if it is of a kind that burns.
void set_alight(const Obstacle &obstacle);

// Called once a frame, whether firing or not, to put out old ones.
void update_laser_fires();
