// The laser fired from the headlights of the player's car or motorbike.
#pragma once

#include "core/natives.h"

// Called once a frame with the car or motorbike the player is driving, if any,
// and whether the button to fire is held. It is aimed once, as the button goes
// down, and from then on only turns with the vehicle.
void update_headlight_laser(Vehicle vehicle, bool held);
