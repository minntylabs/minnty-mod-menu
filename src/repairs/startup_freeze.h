// Stops the game from sometimes freezing for ever during the Rockstar startup video.
// This mends a fault in the game, so there is no switch for it.
#pragma once

// Call as soon as the .asi is loaded, as the freeze comes before any script runs.
void repair_startup_freeze();
