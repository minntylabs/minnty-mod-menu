// A full-screen look at a vehicle, turning slowly on a black background. The player
// is held still and safe meanwhile, as they can't see what is around them.
#pragma once

#include "core/natives.h"

// False, with a message, at moments when the player can't be held still.
bool showroom_available();

// Asks for this vehicle to be on show. Has to be asked every frame: the showroom
// closes by itself once nobody does.
void show_in_showroom(Hash model);

// Whether it has taken over the screen, rather than still loading the vehicle.
bool showroom_open();

// Called once a frame, after the menu.
void update_showroom();
