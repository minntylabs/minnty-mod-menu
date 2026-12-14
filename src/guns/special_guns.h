// The game's two ray guns, put to other uses: the Unholy Hellbringer fires the
// laser, and the Up-n-Atomizer throws what it hits high into the air.
#pragma once

// Called once a frame.
void update_special_guns();

// Put them in the player's hands, unless the player is in a vehicle.
void equip_laser_gun();
void equip_levitating_gun();
