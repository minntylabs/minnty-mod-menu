// Taking the trigger away from a gun, to fire something else instead. All of these
// are for one frame, and only on foot.
#pragma once

#include "core/natives.h"

// Stops the gun firing its own shots.
void block_own_shots();

// Whether the trigger is held, though its shots are blocked.
bool trigger_held();

// Raises the gun, as the trigger does with others. Returns whether it is up yet.
bool raise_gun(Ped player);
