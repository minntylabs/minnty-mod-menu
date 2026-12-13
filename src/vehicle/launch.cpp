#include "vehicle/launch.h"

#include "vehicle/ramming.h"
#include "core/settings.h"
#include "core/vectors.h"

#include <algorithm>

namespace {

constexpr float kMinSpeed = 1.0f; // in metres a second, as is the next
// Boosts in quick succession would otherwise multiply without end.
constexpr float kMaxBoostedSpeed = 100.0f; // about 225 mph
constexpr float kRadiansPerDegree = 3.14159265f / 180.0f;

// The wheels may still count as touching the ground just after a launch.
constexpr DWORD kAirborneAfterLaunch = 500;

DWORD airborneUntil = 0;
Vehicle jumping = 0; // until it lands

// The velocity after a launch: faster along the ground, and rising from it at
// the launch angle. Measured from the direction of `velocity`.
Vector3 launched(const Vector3 &velocity)
{
	float speed = length(velocity);
	Vector3 forward = velocity * (1.0f / speed);
	Vector3 up = make_vector(0.0f, 0.0f, 1.0f) - forward * forward.z; // at right angles to forward
	up = up * (1.0f / std::max(length(up), 0.01f));

	float boosted = std::max(speed, std::min(speed * (1.0f + launch_boost()), kMaxBoostedSpeed));
	return forward * boosted + up * (boosted * std::tan(launch_angle() * kRadiansPerDegree));
}

} // namespace

void update_launch(Vehicle vehicle, bool pressed)
{
	DWORD now = GetTickCount();
	bool airborne = vehicle && (now < airborneUntil || native::IS_ENTITY_IN_AIR(vehicle));
	if (!airborne || vehicle != jumping) jumping = 0;
	if (!pressed || !vehicle) return;

	// On the ground this follows the slope, so that a launch uphill clears the
	// hill. In the air the rise or fall is ignored, so that each jump in a chain
	// leaves at the same angle, even from a steep fall.
	Vector3 velocity = native::GET_ENTITY_VELOCITY(vehicle);
	if (airborne) velocity = level(velocity);
	if (length(velocity) < kMinSpeed) return;
	release_course();
	set_velocity(vehicle, launched(velocity));
	stop_spinning(vehicle); // or a small bump at take-off would tumble it all the way
	airborneUntil = now + kAirborneAfterLaunch;
	jumping = vehicle;
}

bool in_launched_jump(Vehicle vehicle)
{
	return vehicle && vehicle == jumping;
}
