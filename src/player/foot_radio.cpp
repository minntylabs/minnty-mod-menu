// The game can play the radio anywhere, as if from the player's phone. In vehicles
// that is turned off, so that their own radio works as usual.
#include "player/foot_radio.h"

#include "core/natives.h"
#include "core/switches.h"
#include "vehicle/radio.h"

namespace {

constexpr DWORD kCheckEvery = 500; // ms, as it can take a moment to tune
constexpr int kMostTries = 10; // then whatever station is playing will do

bool playing = false;
bool tuned = false; // since it started. After that the station is left alone
int tries = 0;
DWORD nextCheck = 0;
std::string station; // the last one heard, to carry on with

void play(bool on)
{
	native::SET_MOBILE_RADIO_ENABLED_DURING_GAMEPLAY(on);
	native::SET_MOBILE_PHONE_RADIO_STATE(on);
	playing = on;
	tuned = false;
	tries = 0;
}

void tune()
{
	if (native::IS_RADIO_RETUNING()) return;
	if (station.empty() && self_radio_available()) station = kSelfRadio;
	const std::string current = current_station();
	if (current.empty()) tuned = false;
	if (!tuned && !station.empty() && current != station && (current.empty() || tries < kMostTries))
	{
		tries++;
		native::SET_RADIO_TO_STATION_NAME(station.c_str());
		return;
	}
	tuned = !current.empty();
	if (tuned) station = current;
}

} // namespace

bool foot_radio_playing()
{
	return playing;
}

void set_foot_station(const std::string &name)
{
	station = name;
	tuned = false;
	tries = 0;
	nextCheck = 0;
}

void update_foot_radio()
{
	const bool inVehicle = own_radio_in_vehicle();
	const bool wanted = active(switches::alwaysOnRadio) && !inVehicle && !native::IS_CUTSCENE_PLAYING();
	if (wanted != playing)
	{
		play(wanted);
		nextCheck = 0;
	}
	const DWORD now = GetTickCount();
	if (now < nextCheck) return;
	nextCheck = now + kCheckEvery;
	if (playing)
		tune();
	else if (inVehicle && !current_station().empty())
		station = current_station();
}
