#include "player/weapons.h"

#include "core/natives.h"
#include "core/switches.h"
#include "player/parachute.h"
#include "player/super_jump.h"

namespace {

struct Weapon
{
	const char *name;
	Hash model;
};

constexpr Weapon kWeapons[] = {
#include "data/weapons.inc"
};

// Often enough to follow a change of character, or losing them on arrest
constexpr DWORD kCheckEvery = 2000;
constexpr int kAmmo = 1000;

DWORD nextCheck = 0;

void give(bool onlyMissing)
{
	Ped ped = native::PLAYER_PED_ID();
	for (const Weapon &weapon : kWeapons)
	{
		if (weapon.model == kParachute && super_jumping()) continue; // given back on landing
		if (native::IS_WEAPON_VALID(weapon.model) && !(onlyMissing && native::HAS_PED_GOT_WEAPON(ped, weapon.model)))
			native::GIVE_WEAPON_TO_PED(ped, weapon.model, kAmmo, false, false);
	}
}

} // namespace

void give_all_weapons()
{
	give(false);
}

void update_weapons()
{
	DWORD now = GetTickCount();
	if (!active(switches::allWeapons) || now < nextCheck) return;
	nextCheck = now + kCheckEvery;
	give(true);
}

void equip_weapon(Hash weapon)
{
	const Ped ped = native::PLAYER_PED_ID();
	if (!native::HAS_PED_GOT_WEAPON(ped, weapon)) native::GIVE_WEAPON_TO_PED(ped, weapon, kAmmo, false, false);
	native::SET_CURRENT_PED_WEAPON(ped, weapon, true);
}
