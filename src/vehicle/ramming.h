// Knocking other vehicles out of the way, as though the player's were very heavy.
#pragma once

#include "core/natives.h"

// Called once a frame with the car or motorbike the player is driving, if any.
void update_ramming(Vehicle vehicle);

// Stop holding the vehicle to its course after a collision, for when something
// else is about to change its speed.
void release_course();
