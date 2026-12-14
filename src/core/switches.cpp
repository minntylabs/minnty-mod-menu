#include "core/switches.h"

#include "core/files.h"

namespace {

constexpr char kSection[] = "Switches";

Switch *const all[] = {
	&switches::allCheats,
	&switches::playerInvincible, &switches::neverWanted, &switches::superJump, &switches::superRun,
	&switches::allWeapons,
	&switches::laserGun, &switches::levitatingGun,
	&switches::startInSeat, &switches::vehicleInvincible, &switches::seatBelt,
	&switches::jump, &switches::boost, &switches::knockAside,
	&switches::extraChaos, &switches::laser, &switches::noHelmet,
	&switches::selfRadioFirst, &switches::skipAdverts, &switches::alwaysOnRadio, &switches::autoCamera,
};

// Apart from MinntyModMenu.ini, which is for editing by hand.
std::string saved_file()
{
	return file_beside_module("Switches.ini");
}

} // namespace

void load_switches()
{
	const std::string file = saved_file();
	for (Switch *each : all)
		each->on = GetPrivateProfileIntA(kSection, each->savedAs, each->on, file.c_str()) != 0;
}

void flip(Switch &which)
{
	which.on = !which.on;
	if (which.savedAs) WritePrivateProfileStringA(kSection, which.savedAs, which.on ? "1" : "0", saved_file().c_str());
}
