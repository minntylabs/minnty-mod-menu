#include "guns/laser_gun.h"

#include "core/vectors.h"
#include "guns/gun_aim.h"
#include "laser/laser.h"
#include "laser/laser_light.h"

#include <initializer_list>

namespace {

constexpr int kPlayerControls = 0;
constexpr int kAttack = 24, kAttack2 = 257, kMeleeAttack = 142; // all on the trigger, or the left mouse button
constexpr int kAim = 25;
constexpr int kIsAiming = 78; // one of the game's flags for people

// Very close things can be beside or behind the end of the barrel.
constexpr float kLeastForward = 0.5f;

Vector3 direction_from(const Vector3 &start, Ped player)
{
	const Vector3 forward = camera_direction();
	const Vector3 towards = unit(under_crosshair(player, kLaserRange, kLeavesToo, player).where - start);
	return dot(towards, forward) < kLeastForward ? forward : towards;
}

} // namespace

void update_laser_gun(Ped player)
{
	if (native::IS_PED_IN_ANY_VEHICLE(player, true)) return;
	for (int control : {kAttack, kAttack2, kMeleeAttack}) native::DISABLE_CONTROL_ACTION(kPlayerControls, control, true);
	if (!native::IS_DISABLED_CONTROL_PRESSED(kPlayerControls, kAttack)) return;
	// The trigger alone raises the gun, as it does with others.
	native::SET_CONTROL_VALUE_NEXT_FRAME(kPlayerControls, kAim, 1.0f);
	if (!native::GET_PED_CONFIG_FLAG(player, kIsAiming)) return;
	const Vector3 start = muzzle(player);
	fire_laser({{start, direction_from(start, player)}}, player, kLeavesToo);
	light_laser_source(start);
}
