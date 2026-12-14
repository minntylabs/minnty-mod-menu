// The other vehicles around the player's.
#pragma once

#include "core/natives.h"

#include <vector>

// Those whose centres are within `metres`, apart from trains.
std::vector<Vehicle> vehicles_near(Vehicle vehicle, float metres);
