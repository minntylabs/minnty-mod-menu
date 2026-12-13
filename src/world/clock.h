// The time of day in the game.
#pragma once

void go_forward_an_hour();
void go_back_an_hour();

// Goes forward to 6 in the morning or evening, whichever is sooner, and returns
// the hour it has become.
int go_to_next_six();

// Called once a frame.
void update_clock();
