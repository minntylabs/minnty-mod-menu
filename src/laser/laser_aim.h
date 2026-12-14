// Aim assist: which vehicle the headlight laser should be fired at.
#pragma once

#include "core/natives.h"

// The nearest vehicle in front of the player's, within the angle set and `range`
// metres, that isn't wrecked or behind something. 0 if there is none.
Vehicle laser_target(Vehicle vehicle, float range);

Vector3 middle_of(Vehicle vehicle);
