// Jumping very high on foot with the game's own jump button. It works in the air
// too, so that jumps can be chained, and the left stick steers until landing.
// B, or left Ctrl, comes straight down fast.
#pragma once

// Called once a frame.
void update_super_jump();

// Whether the player is in the air from one.
bool super_jumping();
