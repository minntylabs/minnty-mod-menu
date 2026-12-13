#include "vehicle/radio.h"

#include "core/switches.h"
#include "core/natives.h"
#include "menu/message.h"

#include <cstring>

namespace {

constexpr char kSelfRadio[] = "RADIO_19_USER";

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

struct Adverts
{
	bool skipped = false;
	Vehicle vehicle = 0; // the one the player was in when this was last set
} adverts;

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

// The game lists only the stations that can be chosen at the moment.
bool self_radio_available()
{
	int count = native::GET_NUM_UNLOCKED_RADIO_STATIONS();
	for (int i = 0; i < count; i++)
		if (is_self_radio(native::GET_RADIO_STATION_NAME(i))) return true;
	return false;
}

bool vehicle_has_radio()
{
	return native::DOES_PLAYER_VEH_HAVE_RADIO();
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

// Set again in each vehicle, in case loading a saved game or a mission undid it.
void update_adverts()
{
	const bool skip = switches::skipAdverts.on;
	Vehicle vehicle = current_vehicle();
	if (skip == adverts.skipped && (!skip || vehicle == adverts.vehicle)) return;
	adverts = {skip, vehicle};
	native::SET_RADIO_STATION_MUSIC_ONLY(kSelfRadio, skip);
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
		if (entering && switches::selfRadioFirst.on && self_radio_available()) preset_vehicle(entering);
	}

	Vehicle vehicle = current_vehicle();
	if (vehicle != tuning.vehicle)
	{
		tuning.vehicle = vehicle;
		tuning.pending = vehicle && switches::selfRadioFirst.on && self_radio_available();
		tuning.wasTuned = false;
		tuning.nextCheck = now;
		tuning.giveUp = now + kGiveUpAfter;
		if (tuning.pending) preset_vehicle(vehicle);
	}

	if (!tuning.pending || now < tuning.nextCheck) return;
	tuning.nextCheck = now + kCheckEvery;
	if (!switches::selfRadioFirst.on || now >= tuning.giveUp)
	{
		tuning.pending = false;
		return;
	}
	if (!vehicle_has_radio() || native::IS_RADIO_RETUNING()) return;

	bool tuned = on_self_radio();
	if (!tuned) native::SET_RADIO_TO_STATION_NAME(kSelfRadio);
	tuning.pending = !(tuned && tuning.wasTuned);
	tuning.wasTuned = tuned;
}

} // namespace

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
	update_adverts(); // first, so that the station doesn't start with one
	update_default_station();
}
