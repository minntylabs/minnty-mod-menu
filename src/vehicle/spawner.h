// Making vehicles appear.
#pragma once

#include "core/natives.h"

#include <string>

// The game's number for a model, from its internal name.
Hash model_called(const std::string &name);

// Starts loading the vehicle, which appears once that is done. False if the game
// has no such vehicle. Replaces any request still waiting.
bool spawn_vehicle(Hash model);

// Called once a frame.
void update_spawner();
