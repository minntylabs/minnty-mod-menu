// Holds the player still in the pose of a leap, as the game would otherwise make
// them flail while falling.
#pragma once

#include "core/natives.h"

void prepare_jump_pose(); // called for a while before it is needed, as it has to load
void hold_jump_pose(Ped player); // called every frame in the air
void drop_jump_pose(Ped player); // back to what the game would do
