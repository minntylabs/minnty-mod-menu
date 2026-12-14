#include "player/falling.h"

namespace {

constexpr int kSuppressInAirEvent = 150; // one of the game's flags that last a frame
constexpr int kFall = 423, kHighFall = 396; // the game's numbers for these actions

bool falling(Ped player)
{
	return native::GET_IS_TASK_ACTIVE(player, kFall) || native::GET_IS_TASK_ACTIVE(player, kHighFall) ||
		native::IS_PED_IN_PARACHUTE_FREE_FALL(player) || native::IS_PED_RAGDOLL(player);
}

} // namespace

void block_falling(Ped player)
{
	native::SET_PED_RESET_FLAG(player, kSuppressInAirEvent, true);
}

bool stop_falling(Ped player)
{
	if (!falling(player)) return false;
	native::CLEAR_PED_TASKS_IMMEDIATELY(player);
	return true;
}
