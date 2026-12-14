// The time of day in the game.
#pragma once

void go_forward_an_hour();
void go_back_an_hour();

// Goes forward to 6 in the morning or evening, whichever is sooner, and returns
// the hour it has become.
int go_to_next_six();

// Goes forward to the next time it is this hour, from 0 to 23.
void go_to_next(int hour);

// Called once a frame.
void update_clock();
