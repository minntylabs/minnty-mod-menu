// The boost is a push, like a stronger engine's, not a set speed. The game's own
// hills, drag and bumps still act on the vehicle, and the push only partly makes
// up for them.
#include "vehicle/nitro.h"

#include "core/settings.h"
#include "core/vectors.h"

#include <algorithm>

namespace {

// Roughly the game's air resistance, as a multiple of the speed squared. At
// twice the top speed it is far more than an engine can overcome.
constexpr float kDrag = 0.001f;

// The push is steady, then fades as the boosted top speed nears. Together these
// take a vehicle at its normal top speed to the boosted one in the time set.
constexpr float kSteadyShare = 1.35f, kFadeShare = 4.3f;

constexpr float kMinSpeedForSlope = 3.0f; // metres a second
constexpr float kLongestFrame = 0.1f;     // seconds

// In metres a second, every second
float push(float speed, float topSpeed)
{
	float boostedTop = topSpeed * nitro_top_speed();
	float steady = (boostedTop - topSpeed) * kSteadyShare / nitro_seconds();
	float fading = (boostedTop - speed) * kFadeShare / nitro_seconds();
	return std::max(std::min(steady, fading) + kDrag * speed * speed, 0.0f);
}

// Where the vehicle points, but climbing only as steeply as it is travelling:
// otherwise a motorbike on its back wheel would take off.
Vector3 push_direction(Vehicle vehicle, const Vector3 &velocity)
{
	Vector3 direction = level(native::GET_ENTITY_FORWARD_VECTOR(vehicle));
	direction = direction * (1.0f / std::max(length(direction), 0.01f));
	float levelSpeed = length(level(velocity));
	if (levelSpeed > kMinSpeedForSlope) direction.z = velocity.z / levelSpeed;
	return direction * (1.0f / length(direction));
}

} // namespace

void update_nitro(Vehicle vehicle, bool held)
{
	if (!held || !vehicle || native::IS_ENTITY_IN_AIR(vehicle)) return;
	float topSpeed = native::GET_VEHICLE_MODEL_ESTIMATED_MAX_SPEED(native::GET_ENTITY_MODEL(vehicle));
	if (topSpeed <= 0.0f) return;

	Vector3 velocity = native::GET_ENTITY_VELOCITY(vehicle);
	Vector3 direction = push_direction(vehicle, velocity);
	float seconds = std::min(native::GET_FRAME_TIME(), kLongestFrame);
	set_velocity(vehicle, velocity + direction * (push(dot(velocity, direction), topSpeed) * seconds));
}
