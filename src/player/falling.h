// The game's own falling, in which the player screams, flails and can't be
// moved as a script wants.
#pragma once

#include "core/natives.h"

// For one frame: keeps the game from starting it.
void block_falling(Ped player);

// In case it has started all the same, or skydiving has, or the player has gone
// limp. Returns whether anything had to be stopped, which ends animations too.
bool stop_falling(Ped player);
