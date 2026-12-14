// A gun that fires the laser instead of its own shots.
#pragma once

#include "core/natives.h"

// Called every frame that the player has it in their hands. It fires wherever the
// crosshair points for as long as the trigger is held. Does nothing in vehicles.
void update_laser_gun(Ped player);
