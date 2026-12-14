// Giving the player weapons.
#pragma once

#include "core/natives.h"

// Those the player already has are filled up too.
void give_all_weapons();

// Called once a frame. Replaces whatever the player is missing.
void update_weapons();

// Puts one in the player's hands, giving it to them first if they don't have it.
void equip_weapon(Hash weapon);
