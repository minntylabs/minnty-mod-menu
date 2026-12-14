#include "laser/headlight_laser.h"

#include "core/vectors.h"
#include "laser/laser.h"
#include "laser/laser_aim.h"
#include "laser/laser_light.h"

#include <vector>

namespace {

constexpr float kAimRange = 200.0f; // metres. The beam itself goes on much further
constexpr float kAheadOfVehicle = 0.9f, kAboveVehicle = 0.5f; // so that the light falls on the bonnet

// Kept from when the button goes down until it is let go
struct Firing
{
	Vehicle vehicle = 0; // the player's. 0 when not firing
	bool atTarget = false; // or else straight ahead
	Vector3 aimedAt = {};  // measured from the player's vehicle, so it doesn't follow the target
} firing;

Firing aim(Vehicle vehicle)
{
	Firing result;
	result.vehicle = vehicle;
	if (const Vehicle target = laser_target(vehicle, kAimRange))
	{
		const Vector3 middle = middle_of(target);
		result.atTarget = true;
		result.aimedAt = native::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(vehicle, middle.x, middle.y, middle.z);
	}
	return result;
}

Vector3 direction_from(const Vector3 &start)
{
	if (!firing.atTarget) return native::GET_ENTITY_FORWARD_VECTOR(firing.vehicle);
	const Vector3 &at = firing.aimedAt;
	return unit(native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(firing.vehicle, at.x, at.y, at.z) - start);
}

// One for a motorbike with a single light
std::vector<Vector3> headlights(Vehicle vehicle)
{
	std::vector<Vector3> found;
	for (const char *name : {"headlight_l", "headlight_r"})
	{
		const int bone = native::GET_ENTITY_BONE_INDEX_BY_NAME(vehicle, name);
		if (bone != -1) found.push_back(native::GET_WORLD_POSITION_OF_ENTITY_BONE(vehicle, bone));
	}
	if (found.empty()) // a vehicle without any: the middle of its front
	{
		Vector3 low = {}, high = {};
		native::GET_MODEL_DIMENSIONS(native::GET_ENTITY_MODEL(vehicle), &low, &high);
		found.push_back(native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(vehicle, 0.0f, high.y, (low.z + high.z) / 2.0f));
	}
	return found;
}

void light_front(Vehicle vehicle)
{
	Vector3 low = {}, high = {};
	native::GET_MODEL_DIMENSIONS(native::GET_ENTITY_MODEL(vehicle), &low, &high);
	for (float height : {(low.z + high.z) / 2.0f, high.z + kAboveVehicle})
		light_laser_source(native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(vehicle, 0.0f, high.y + kAheadOfVehicle, height));
}

} // namespace

void update_headlight_laser(Vehicle vehicle, bool held)
{
	if (!vehicle || !held)
	{
		firing = Firing();
		return;
	}
	if (firing.vehicle != vehicle) firing = aim(vehicle);
	std::vector<LaserRay> rays;
	for (const Vector3 &start : headlights(vehicle)) rays.push_back({start, direction_from(start)});
	// Leaves don't get in the way of a vehicle it was aimed at.
	fire_laser(rays, vehicle, firing.atTarget ? kStopsLaser : kLeavesToo);
	light_front(vehicle);
}
