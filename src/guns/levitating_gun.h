// A gun that throws the vehicles and people it hits through the air, away from the
// player in a random direction.
#pragma once

#include "core/natives.h"

// Called every frame that `gun` is in the player's hands and this is switched on.
void update_levitating_gun(Ped player, Hash gun);
