// Self Radio: tuned to by default in every vehicle, and skipping its tracks.
#pragma once

#include <string>

constexpr char kSelfRadio[] = "RADIO_19_USER"; // the game's name for it

// Whether it can be chosen at the moment
bool self_radio_available();

// Whether the player is in a vehicle that has one
bool own_radio_in_vehicle();

// The game's name for what is playing, anywhere. Empty if the radio is off.
std::string current_station();

// Stops tuning it to Self Radio, until the player gets into another.
void leave_vehicle_radio_alone();

void skip_radio_track();

// Called once a frame.
void update_radio();
