// Boosting the player's car or motorbike into a long jump with D-pad up.
// It works in the air too, so that jumps can be chained.
#pragma once

#include "core/natives.h"

// Called once a frame with the car or motorbike the player is driving, if any.
void update_launch(Vehicle vehicle, bool pressed);

// Whether the vehicle is still in the air from such a jump.
bool in_launched_jump(Vehicle vehicle);
