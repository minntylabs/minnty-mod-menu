// Speeding the player's car or motorbike past its top speed while A is held.
#pragma once

#include "core/natives.h"

// Called once a frame with the car or motorbike the player is driving, if any.
void update_nitro(Vehicle vehicle, bool held);
