// Choosing the radio station from the menu, on foot or in a vehicle.
#pragma once

#include <string>

// As the game shows it, or OFF.
std::string radio_station_name();

// Goes to the next (1) or the one before (-1), around from the last to the first.
void change_radio_station(int by);
