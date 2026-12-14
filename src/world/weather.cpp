#include "world/weather.h"

#include "core/natives.h"
#include "core/switches.h"

namespace {

std::string chosen; // since the game started
bool kept = false;

} // namespace

const std::vector<Weather> &weathers()
{
	static const std::vector<Weather> all = {
		{"VERY SUNNY", "EXTRASUNNY"}, {"CLEAR", "CLEAR"}, {"SOME CLOUD", "CLOUDS"}, {"OVERCAST", "OVERCAST"},
		{"SMOG", "SMOG"}, {"FOG", "FOGGY"}, {"RAIN", "RAIN"}, {"THUNDERSTORM", "THUNDER"},
		{"CLEARING UP", "CLEARING"}, {"LIGHT SNOW", "SNOWLIGHT"}, {"SNOW", "SNOW"}, {"BLIZZARD", "BLIZZARD"},
		{"CHRISTMAS SNOW", "XMAS"}, {"HALLOWEEN", "HALLOWEEN"},
	};
	return all;
}

void set_weather(const std::string &type)
{
	chosen = type;
	native::CLEAR_OVERRIDE_WEATHER();
	kept = false; // until the next update
	native::SET_WEATHER_TYPE_NOW_PERSIST(type.c_str());
	native::CLEAR_WEATHER_TYPE_PERSIST();
}

void update_weather()
{
	const bool keep = active(switches::keepWeather) && !chosen.empty();
	if (keep == kept) return;
	if (keep)
		native::SET_OVERRIDE_WEATHER(chosen.c_str());
	else
		native::CLEAR_OVERRIDE_WEATHER();
	kept = keep;
}
