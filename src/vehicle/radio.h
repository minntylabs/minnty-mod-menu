// Self Radio: tuned to by default in every vehicle, and skipping its tracks.
#pragma once

constexpr char kSelfRadio[] = "RADIO_19_USER"; // the game's name for it

// Whether it can be chosen at the moment
bool self_radio_available();

void skip_radio_track();

// Called once a frame.
void update_radio();
