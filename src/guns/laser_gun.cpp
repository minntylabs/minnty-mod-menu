#include "guns/laser_gun.h"

#include "core/camera.h"
#include "core/vectors.h"
#include "guns/gun_aim.h"
#include "guns/trigger.h"
#include "laser/laser.h"
#include "laser/laser_light.h"

namespace {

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
	block_own_shots();
	if (!trigger_held() || !raise_gun(player)) return;
	const Vector3 start = muzzle(player);
	fire_laser({{start, direction_from(start, player)}}, player, kLeavesToo);
	light_laser_source(start);
}
