// Plays the laser's sound through Windows, in the game's own volume group.
#pragma once

// Called every frame that the laser is firing. The sound stops by itself soon after
// the calls do, so it also stops when the game is paused.
void keep_laser_sounding();
