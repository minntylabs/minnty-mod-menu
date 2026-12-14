#include "player/parachute.h"

static Ped owner = 0;

void put_parachute_away(Ped player)
{
	if (!native::HAS_PED_GOT_WEAPON(player, kParachute)) return;
	if (owner != player) give_parachute_back();
	native::REMOVE_WEAPON_FROM_PED(player, kParachute);
	owner = player;
}

void give_parachute_back()
{
	if (owner && native::DOES_ENTITY_EXIST(owner)) native::GIVE_WEAPON_TO_PED(owner, kParachute, 1, false, false);
	owner = 0;
}
