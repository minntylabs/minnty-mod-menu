// A stand-in for Script Hook V and the game: it loads the real MinntyModMenu.asi,
// answers the script functions from a small pretend world, and records the calls.
#pragma once

#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include <windows.h>

namespace fake {

constexpr int kPlayerPed = 1, kPlayer = 0;

using Arguments = std::vector<UINT64>;

struct Vec
{
	float x = 0, y = 0, z = 0;
};

struct Car
{
	UINT64 model;
	Vec position, velocity;
	float engine = 1000;
	bool dead = false;
	bool touching = false; // the player's vehicle
	bool person = false;   // rather than a car
	bool limp = false;     // if a person
};

struct World
{
	int inVehicle = 0;
	int stars = 0;
	bool airborne = false, skydiving = false, falling = false, sprinting = false;
	bool jumpButton = false, boostButton = false, laserButton = false, diveButton = false;
	int inLaser = 0; // the vehicle that a straight line meets, if any
	UINT64 materialInLaser = 0; // or else a part of the map made of this
	int fires = 0;
	UINT64 gun = 0; // in the player's hand
	bool trigger = false, aiming = false, shooting = false;
	float steering = 0, stickAhead = 0; // the left stick
	int clock = 14 * 3600 + 30 * 60; // seconds
	std::string weather, keptWeather;
	std::map<int, Car> cars;
	std::map<UINT64, int> weapons;
	bool vehicleRadio = false, phoneRadio = false, cutscene = false;
	std::string station; // on the radio
	bool modelsLoad = true;
	bool helmet = false, helmetAllowed = true;
	bool ownCamera = false; // rather than the game's
	std::map<int, bool> frozen;
	int nextCar = 100;
};

extern World world;
extern std::vector<std::string> screen;            // the text drawn in the last frame
extern std::vector<std::string> drawing;           // everything drawn in it, for previews
extern std::map<UINT64, std::vector<Arguments>> calls; // in the last run of frames, by identifier

bool load_menu();
void frames(int count); // also forgets earlier calls
void press(DWORD key);  // and lets go, then runs a frame
bool shows(const std::string &text);
float as_float(UINT64 argument);

} // namespace fake
