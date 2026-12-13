#pragma once

#include <string>
#include <vector>

struct Weather
{
	const char *name; // in the menu
	const char *type; // the game's name for it
};

const std::vector<Weather> &weathers();

// Changes the weather at once. It stays while KEEP THIS WEATHER is on, and
// otherwise until the game next changes it.
void set_weather(const std::string &type);

// Called once a frame.
void update_weather();
