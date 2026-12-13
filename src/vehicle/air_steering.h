// Steering the player's car or motorbike while it is in a jump made with D-pad
// up. Both the way it points and the way it travels turn together.
#pragma once

#include "core/natives.h"

// Called once a frame. `vehicle` is the one in such a jump, if any, and
// `steering` is from -1, full left, to 1, full right.
void update_air_steering(Vehicle vehicle, float steering);
