// A gun that throws the vehicles and people it hits high into the air.
#pragma once

#include "core/natives.h"

// Called once a frame, with whether it is switched on and in the player's hands.
void update_levitating_gun(Ped player, bool inHand);
