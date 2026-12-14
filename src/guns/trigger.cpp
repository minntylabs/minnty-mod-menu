#include "guns/trigger.h"

#include <initializer_list>

namespace {

constexpr int kPlayerControls = 0;
constexpr int kAttack = 24, kAttack2 = 257, kMeleeAttack = 142; // all on the trigger, or the left mouse button
constexpr int kAim = 25;
constexpr int kIsAiming = 78; // one of the game's flags for people

} // namespace

void block_own_shots()
{
	for (int control : {kAttack, kAttack2, kMeleeAttack}) native::DISABLE_CONTROL_ACTION(kPlayerControls, control, true);
}

bool trigger_held()
{
	return native::IS_DISABLED_CONTROL_PRESSED(kPlayerControls, kAttack);
}

bool raise_gun(Ped player)
{
	native::SET_CONTROL_VALUE_NEXT_FRAME(kPlayerControls, kAim, 1.0f);
	return native::GET_PED_CONFIG_FLAG(player, kIsAiming);
}
