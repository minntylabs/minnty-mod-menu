// Keeps the radio playing when the player isn't in a vehicle that has one.
#pragma once

#include <string>

bool foot_radio_playing();

// Tunes to it if it is playing, and otherwise starts with it next time.
void set_foot_station(const std::string &name);

// Called once a frame.
void update_foot_radio();
