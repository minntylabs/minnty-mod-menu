// Damage to a vehicle that the player has driven into.
#pragma once

#include "core/natives.h"

// `speed` is how fast the two met, in metres a second.
void damage_from_crash(Vehicle hit, Vehicle by, float speed);
