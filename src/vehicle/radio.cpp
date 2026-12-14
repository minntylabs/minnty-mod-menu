#include "vehicle/radio.h"

#include "core/switches.h"
#include "core/natives.h"
#include "menu/message.h"

#include <cstring>

namespace {

// The radio only comes on once the engine runs, so tuning is retried for a
// while. Success means still being on Self Radio at the following check, as the
// game may tune to a station of its own just after the player gets in.
constexpr DWORD kCheckEvery = 1000, kGiveUpAfter = 12000;

constexpr WORD kNextTrackScanCode = 0x0D; // the = key, the game's default
constexpr DWORD kKeyHeldFor = 100;

struct Tuning
{
	Vehicle vehicle = 0;  // the one the player is in
	Vehicle entering = 0; // the one they are walking up to
	bool pending = false;
	bool wasTuned = false;
	DWORD nextCheck = 0;
	DWORD giveUp = 0;
} tuning;

bool keyHeld = false;
DWORD keyReleaseTime;

bool is_self_radio(const char *station)
{
	return station && strcmp(station, kSelfRadio) == 0;
}

bool on_self_radio()
{
	return is_self_radio(native::GET_PLAYER_RADIO_STATION_NAME());
}

Vehicle current_vehicle()
{
	Ped ped = native::PLAYER_PED_ID();
	return native::IS_PED_IN_ANY_VEHICLE(ped, false) ? native::GET_VEHICLE_PED_IS_IN(ped, false) : 0;
}

void press_next_track(bool down)
{
	INPUT input = {};
	input.type = INPUT_KEYBOARD;
	input.ki.wScan = kNextTrackScanCode;
	input.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP);
	SendInput(1, &input, sizeof input);
	keyHeld = down;
}

// Makes Self Radio the station that the vehicle starts on.
void preset_vehicle(Vehicle vehicle)
{
	native::SET_VEH_RADIO_STATION(vehicle, kSelfRadio);
}

// Tunes once each time the player gets into a vehicle, and then leaves the radio
// alone so that another station can be chosen.
void update_default_station()
{
	Ped ped = native::PLAYER_PED_ID();
	DWORD now = GetTickCount();

	Vehicle entering = native::GET_VEHICLE_PED_IS_TRYING_TO_ENTER(ped);
	if (entering != tuning.entering)
	{
		tuning.entering = entering;
		if (entering && active(switches::selfRadioFirst) && self_radio_available()) preset_vehicle(entering);
	}

	Vehicle vehicle = current_vehicle();
	if (vehicle != tuning.vehicle)
	{
		tuning.vehicle = vehicle;
		tuning.pending = vehicle && active(switches::selfRadioFirst) && self_radio_available();
		tuning.wasTuned = false;
		tuning.nextCheck = now;
		tuning.giveUp = now + kGiveUpAfter;
		if (tuning.pending) preset_vehicle(vehicle);
	}

	if (!tuning.pending || now < tuning.nextCheck) return;
	tuning.nextCheck = now + kCheckEvery;
	if (!active(switches::selfRadioFirst) || now >= tuning.giveUp)
	{
		tuning.pending = false;
		return;
	}
	if (!native::DOES_PLAYER_VEH_HAVE_RADIO() || native::IS_RADIO_RETUNING()) return;

	bool tuned = on_self_radio();
	if (!tuned) native::SET_RADIO_TO_STATION_NAME(kSelfRadio);
	tuning.pending = !(tuned && tuning.wasTuned);
	tuning.wasTuned = tuned;
}

} // namespace

bool own_radio_in_vehicle()
{
	return native::IS_PED_IN_ANY_VEHICLE(native::PLAYER_PED_ID(), false) && native::DOES_PLAYER_VEH_HAVE_RADIO();
}

std::string current_station()
{
	const char *name = native::GET_PLAYER_RADIO_STATION_NAME();
	return name && std::string(name) != "OFF" ? name : "";
}

void leave_vehicle_radio_alone()
{
	tuning.pending = false;
}

// The game lists only the stations that can be chosen at the moment.
bool self_radio_available()
{
	int count = native::GET_NUM_UNLOCKED_RADIO_STATIONS();
	for (int i = 0; i < count; i++)
		if (is_self_radio(native::GET_RADIO_STATION_NAME(i))) return true;
	return false;
}

// Presses the game's own key for this. The script function for
// skipping, SKIP_RADIO_FORWARD, doesn't work for Self Radio.
void skip_radio_track()
{
	if (!on_self_radio())
	{
		show_message("only Self Radio can skip tracks");
		return;
	}
	if (keyHeld) return;
	press_next_track(true);
	keyReleaseTime = GetTickCount() + kKeyHeldFor;
}

void update_radio()
{
	if (keyHeld && GetTickCount() >= keyReleaseTime) press_next_track(false);
	update_default_station();
}
