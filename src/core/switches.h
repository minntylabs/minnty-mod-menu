// Everything in the menu that is either on or off.
#pragma once

struct Switch
{
	const char *label; // in the menu
	const char *savedAs; // null if it goes back to normal when the game restarts
	bool on;
	bool independent = false; // works even while ALL CHEATS is off
};

namespace switches {

// While this is off, none of the others do anything, but each remembers its setting.
inline Switch allCheats = {"ALL CHEATS", "AllCheats", true, true};

inline Switch playerInvincible = {"INVINCIBLE", "PlayerInvincible", true};
inline Switch neverWanted = {"NEVER WANTED", "NeverWanted", false};
inline Switch superJump = {"SUPER JUMP (X)", "SuperJump", false};
inline Switch superRun = {"SUPER RUN (A)", "SuperRun", false};
inline Switch allWeapons = {"ALWAYS HAVE ALL", "AlwaysHaveAllWeapons", true};
inline Switch laserGun = {"HELLBRINGER: LASER", "LaserGun", true};
inline Switch levitatingGun = {"UP-N-ATOMIZER: LEVITATE", "LevitatingGun", true};

inline Switch startInSeat = {"START IN DRIVER'S SEAT", "StartInDriversSeat", true, true};
inline Switch vehicleInvincible = {"INVINCIBLE", "VehicleInvincible", true};
inline Switch seatBelt = {"SEAT BELT", "SeatBelt", true};
inline Switch jump = {"JUMP (D-PAD UP)", "Jump", true};
inline Switch boost = {"BOOST WITH A", "Boost", true};
inline Switch knockAside = {"KNOCK ASIDE", "KnockAside", true};
inline Switch extraChaos = {"EXTRA CHAOS", "ExtraChaos", false};
inline Switch laser = {"LASER (HOLD D-PAD RIGHT)", "Laser", true};
inline Switch noHelmet = {"NO BIKE HELMET", "NoBikeHelmet", true};

inline Switch selfRadioFirst = {"SELF RADIO FIRST", "SelfRadioFirst", true};
inline Switch skipAdverts = {"SKIP ADVERTS", "SkipAdverts", true};
inline Switch alwaysOnRadio = {"ALWAYS-ON RADIO", "AlwaysOnRadio", false};
inline Switch autoCamera = {"AUTO CAMERA", "AutoCamera", true};

// Not saved, as they change the world rather than how the player plays.
inline Switch stopClock = {"STOP THE CLOCK", nullptr, false};
inline Switch keepWeather = {"KEEP THIS WEATHER", nullptr, false};

} // namespace switches

// Whether what it stands for should be happening.
inline bool active(const Switch &which)
{
	return which.on && (which.independent || switches::allCheats.on);
}

// Puts them back as they were left when the game was last played.
void load_switches();

// Changes one and saves it.
void flip(Switch &which);
