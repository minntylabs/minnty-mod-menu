#include "player/radio_station.h"

#include "core/game_text.h"
#include "core/natives.h"
#include "menu/message.h"
#include "player/foot_radio.h"
#include "vehicle/radio.h"

#include <vector>

namespace {

// The game goes on reporting the old station for a moment after changing.
constexpr DWORD kTrustChoiceFor = 2000; // ms

std::string chosen;
DWORD trustChoiceUntil = 0;

std::string current()
{
	return GetTickCount() < trustChoiceUntil ? chosen : current_station();
}

// Only those that can be chosen at the moment
std::vector<std::string> stations()
{
	std::vector<std::string> result;
	const int count = native::GET_NUM_UNLOCKED_RADIO_STATIONS();
	for (int i = 0; i < count; i++)
	{
		const char *name = native::GET_RADIO_STATION_NAME(i);
		if (name && *name) result.push_back(name);
	}
	return result;
}

} // namespace

std::string radio_station_name()
{
	const std::string station = current();
	return station.empty() ? "OFF" : game_text(station.c_str(), station);
}

void change_radio_station(int by)
{
	const bool inVehicle = own_radio_in_vehicle();
	if (!inVehicle && !foot_radio_playing())
	{
		show_message("turn on ALWAYS-ON RADIO first");
		return;
	}
	const std::vector<std::string> all = stations();
	if (all.empty()) return;
	const int count = static_cast<int>(all.size());
	const std::string before = current();
	int index = by > 0 ? -1 : count; // if it isn't among them, start from the end
	for (int i = 0; i < count; i++)
		if (all[i] == before) index = i;
	chosen = all[(index + by + count) % count];
	trustChoiceUntil = GetTickCount() + kTrustChoiceFor;

	set_foot_station(chosen);
	if (!inVehicle) return;
	leave_vehicle_radio_alone();
	native::SET_RADIO_TO_STATION_NAME(chosen.c_str());
}
