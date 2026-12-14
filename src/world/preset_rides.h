// A vehicle, time and weather to start with in one go. There are five, each
// changed in the menu and remembered.
#pragma once

#include "core/natives.h"

#include <array>
#include <string>
#include <vector>

// Instead of an hour from 0 to 23
constexpr int kSameTime = -1;
constexpr int kNextSix = -2; // in the morning or evening, whichever is sooner

struct PresetRide
{
	Hash vehicle; // 0 for none
	int hour;
	std::string weather; // the game's name for it, or empty to leave it alone
};

constexpr int kPresetRideCount = 5;
extern std::array<PresetRide, kPresetRideCount> presetRides;

// Puts them back as they were left when the game was last played.
void load_preset_rides();
void save_preset_ride(int index);

// Every choice of time, and what the menu calls one.
std::vector<int> ride_hours();
std::string ride_hour_name(int hour);

std::string ride_vehicle_name(Hash vehicle);
std::string ride_weather_name(const std::string &weather);

// Such as "Bati 801, 6 AM/PM, RAIN"
std::string describe(const PresetRide &ride);

// Goes forward to its time, changes the weather, and spawns its vehicle if the
// player is on foot.
void start_preset_ride(const PresetRide &ride);
