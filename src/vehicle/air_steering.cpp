#include "vehicle/air_steering.h"

#include "core/settings.h"
#include "core/vectors.h"

#include <algorithm>

namespace {

constexpr float kRadiansPerDegree = 3.14159265f / 180.0f;
constexpr float kTimeToFullTurn = 0.25f; // seconds, so that turns start and end smoothly
constexpr float kLongestFrame = 0.1f;    // seconds

Vehicle steered = 0;
float turnRate = 0.0f; // radians a second, to the left

Vector3 turned_left(const Vector3 &vector, float angle)
{
	float c = std::cos(angle), s = std::sin(angle);
	return make_vector(vector.x * c - vector.y * s, vector.x * s + vector.y * c, vector.z);
}

// The game gives the spin around the vehicle's own axes, but sets it around the world's.
Vector3 world_spin(Vehicle vehicle)
{
	Vector3 spin = native::GET_ENTITY_ROTATION_VELOCITY(vehicle);
	Vector3 centre = native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(vehicle, 0.0f, 0.0f, 0.0f);
	Vector3 right = native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(vehicle, 1.0f, 0.0f, 0.0f) - centre;
	Vector3 forward = native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(vehicle, 0.0f, 1.0f, 0.0f) - centre;
	Vector3 up = native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(vehicle, 0.0f, 0.0f, 1.0f) - centre;
	return right * spin.x + forward * spin.y + up * spin.z;
}

} // namespace

void update_air_steering(Vehicle vehicle, float steering)
{
	if (vehicle != steered) turnRate = 0.0f;
	steered = vehicle;
	if (!vehicle || (steering == 0.0f && turnRate == 0.0f)) return;

	float seconds = std::min(native::GET_FRAME_TIME(), kLongestFrame);
	float fullRate = air_steering() * kRadiansPerDegree;
	float wanted = -std::clamp(steering, -1.0f, 1.0f) * fullRate;
	float change = fullRate * seconds / kTimeToFullTurn;
	turnRate = std::clamp(wanted, turnRate - change, turnRate + change);

	set_velocity(vehicle, turned_left(native::GET_ENTITY_VELOCITY(vehicle), turnRate * seconds));
	// Only the turn is replaced: tipping forwards or back is left to the game.
	Vector3 spin = world_spin(vehicle);
	spin.z = turnRate;
	set_spin(vehicle, spin);
}
