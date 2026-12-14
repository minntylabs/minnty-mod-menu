// A laser fired from the headlights of the player's car or motorbike, which
// blows up the vehicles it touches.
#pragma once

#include "core/natives.h"

// Called once a frame with the car or motorbike the player is driving, if any.
void update_laser(Vehicle vehicle, bool held);
