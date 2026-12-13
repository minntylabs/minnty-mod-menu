// Short messages near the bottom of the screen.
#pragma once

#include <string>

// Replaces any message still showing.
void show_message(const std::string &text);

// Called once a frame.
void update_message();
