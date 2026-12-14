#include "world/preset_rides.h"

#include "core/files.h"
#include "menu/message.h"
#include "vehicle/spawner.h"
#include "vehicle/vehicle_list.h"
#include "world/clock.h"
#include "world/weather.h"

#include <cstdlib>

std::array<PresetRide, kPresetRideCount> presetRides = {{
	{model_called("BATI"), kNextSix, "RAIN"},
	{model_called("ZENTORNO"), 12, "EXTRASUNNY"},
	{model_called("DOMINATOR"), 6, "FOGGY"},
	{model_called("HAKUCHOU"), 0, "THUNDER"},
	{model_called("SANDKING"), 15, "XMAS"}, // the snow that settles
}};

namespace {

constexpr char kVehicle[] = "Vehicle", kHour[] = "Hour", kWeather[] = "Weather";
constexpr char kNoWeather[] = "NONE"; // in the file
// In letters, for the menu's width
constexpr size_t kLongestVehicleName = 25, kLongestDescription = 37;

std::string saved_file()
{
	return file_beside_module("Switches.ini"); // along with the switches
}

std::string section(int index)
{
	return "PresetRide" + std::to_string(index + 1);
}

// Empty if it isn't there
std::string read(int index, const char *name)
{
	char text[64];
	GetPrivateProfileStringA(section(index).c_str(), name, "", text, sizeof text, saved_file().c_str());
	return text;
}

void write(int index, const char *name, const std::string &value)
{
	WritePrivateProfileStringA(section(index).c_str(), name, value.c_str(), saved_file().c_str());
}

bool known_weather(const std::string &type)
{
	for (const Weather &each : weathers())
		if (type == each.type) return true;
	return false;
}

// The game's text is in UTF-8, so a letter can take several bytes.
std::string shortened(const std::string &text, size_t most)
{
	const std::string dots = "...";
	size_t letters = 0, cut = 0;
	for (size_t i = 0; i < text.size(); i++)
	{
		const bool startsLetter = (text[i] & 0xC0) != 0x80;
		if (!startsLetter) continue;
		if (letters == most - dots.size()) cut = i;
		if (++letters > most) return text.substr(0, cut) + dots;
	}
	return text;
}

void add(std::string &list, const std::string &text)
{
	list += (list.empty() ? "" : ", ") + text;
}

} // namespace

// Anything missing or unknown stays as it was. Vehicles aren't checked, as the
// game may not have them all ready this early.
void load_preset_rides()
{
	for (int i = 0; i < kPresetRideCount; i++)
	{
		PresetRide &ride = presetRides[i];
		const std::string vehicle = read(i, kVehicle), hour = read(i, kHour), weather = read(i, kWeather);
		if (!vehicle.empty()) ride.vehicle = std::strtoul(vehicle.c_str(), nullptr, 0);
		char *end;
		const long number = std::strtol(hour.c_str(), &end, 10);
		if (end != hour.c_str() && number >= kNextSix && number <= 23) ride.hour = number;
		if (weather == kNoWeather)
			ride.weather.clear();
		else if (known_weather(weather))
			ride.weather = weather;
	}
}

void save_preset_ride(int index)
{
	const PresetRide &ride = presetRides[index];
	write(index, kVehicle, std::to_string(ride.vehicle));
	write(index, kHour, std::to_string(ride.hour));
	write(index, kWeather, ride.weather.empty() ? kNoWeather : ride.weather);
}

std::vector<int> ride_hours()
{
	std::vector<int> result = {kSameTime, kNextSix};
	for (int hour = 0; hour < 24; hour++) result.push_back(hour);
	return result;
}

std::string ride_hour_name(int hour)
{
	if (hour == kSameTime) return "NO CHANGE";
	if (hour == kNextSix) return "6 AM/PM";
	return std::to_string((hour + 11) % 12 + 1) + (hour < 12 ? " AM" : " PM");
}

std::string ride_vehicle_name(Hash vehicle)
{
	if (!vehicle) return "NO VEHICLE";
	const std::string name = vehicle_name(vehicle);
	return name.empty() ? "UNKNOWN VEHICLE" : shortened(name, kLongestVehicleName);
}

std::string ride_weather_name(const std::string &weather)
{
	for (const Weather &each : weathers())
		if (weather == each.type) return each.name;
	return "NO CHANGE";
}

std::string describe(const PresetRide &ride)
{
	std::string rest;
	if (ride.hour != kSameTime) rest += ", " + ride_hour_name(ride.hour);
	if (!ride.weather.empty()) rest += ", " + ride_weather_name(ride.weather);
	return shortened(ride_vehicle_name(ride.vehicle), kLongestDescription - rest.size()) + rest;
}

void start_preset_ride(const PresetRide &ride)
{
	std::string done;
	if (ride.hour != kSameTime)
	{
		if (ride.hour == kNextSix)
			add(done, ride_hour_name(go_to_next_six()));
		else
		{
			go_to_next(ride.hour);
			add(done, ride_hour_name(ride.hour));
		}
	}
	if (!ride.weather.empty())
	{
		set_weather(ride.weather);
		add(done, ride_weather_name(ride.weather));
	}
	// true: climbing into one counts as being in it
	if (ride.vehicle && !native::IS_PED_IN_ANY_VEHICLE(native::PLAYER_PED_ID(), true))
		add(done, spawn_vehicle(ride.vehicle) ? ride_vehicle_name(ride.vehicle) : "the game lacks this vehicle");
	show_message(done.empty() ? "nothing to change" : done);
}
