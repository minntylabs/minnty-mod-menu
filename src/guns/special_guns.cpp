#include "guns/special_guns.h"

#include "core/switches.h"
#include "guns/laser_gun.h"
#include "guns/levitating_gun.h"
#include "menu/message.h"
#include "player/weapons.h"

namespace {

constexpr Hash kUnholyHellbringer = 0x476BF155, kUpNAtomizer = 0xAF3696A1;

void equip(Hash gun, const char *message)
{
	if (native::IS_PED_IN_ANY_VEHICLE(native::PLAYER_PED_ID(), true))
	{
		show_message("get out of the vehicle first");
		return;
	}
	equip_weapon(gun);
	show_message(message);
}

} // namespace

void equip_laser_gun()
{
	equip(kUnholyHellbringer, "laser gun in hand");
}

void equip_levitating_gun()
{
	equip(kUpNAtomizer, "levitating gun in hand");
}

void update_special_guns()
{
	const Ped player = native::PLAYER_PED_ID();
	const bool able = native::IS_PLAYER_CONTROL_ON(native::PLAYER_ID()) && !native::IS_ENTITY_DEAD(player);
	const Hash gun = able ? native::GET_SELECTED_PED_WEAPON(player) : 0;
	if (active(switches::laserGun) && gun == kUnholyHellbringer) update_laser_gun(player);
	if (active(switches::levitatingGun) && gun == kUpNAtomizer) update_levitating_gun(player, gun);
}
