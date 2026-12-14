// Aim assist: which vehicle the laser should snap to.
#pragma once

#include "core/natives.h"

// The nearest vehicle in front of the player's, within the angle set and `range`
// metres, that isn't wrecked or behind something. 0 if there is none. Called once
// a frame while firing, as it stays on each one for a moment.
Vehicle laser_target(Vehicle vehicle, float range);

void forget_laser_target();

Vector3 middle_of(Vehicle vehicle);
