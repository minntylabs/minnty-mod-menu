// A laser fired from the headlights of the player's car or motorbike, which
// blows up the vehicles it touches and sets trees and wood on fire.
#pragma once

#include "core/natives.h"

// Called once a frame with the car or motorbike the player is driving, if any,
// and whether the button to fire is held.
void update_laser(Vehicle vehicle, bool held);
