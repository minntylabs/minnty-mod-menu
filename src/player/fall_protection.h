// Keeps the player from being hurt, screaming or going limp, by falls and knocks at the
// speeds that the super jump and super run reach.
#pragma once

#include <windows.h>

// For this many milliseconds from now. Call again to go on for longer.
void protect_from_falls(DWORD duration);

// Called once a frame, after everything that asks for it.
void update_fall_protection();
