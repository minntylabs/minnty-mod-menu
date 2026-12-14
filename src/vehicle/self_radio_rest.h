// Stops Self Radio from keeping a whole processor core busy. This mends a fault in the
// game rather than changing how it plays, so there is no switch for it.
#pragma once

// Call once, when the game has started.
void let_self_radio_rest();
