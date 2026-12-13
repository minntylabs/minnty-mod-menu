#include "vehicle/crash_damage.h"

#include "core/settings.h"
#include "core/vectors.h"

#include <algorithm>

namespace {

constexpr float kDentPerSpeed = 30.0f, kMaxDent = 2000.0f, kDentRadius = 150.0f;

// Engine and body health both start at 1000. An engine smokes below about 400
// and catches fire below zero, which would soon blow the vehicle up.
constexpr float kHealthLossPerSpeed = 11.0f;
constexpr float kLowestHealth = 50.0f, kUndriveableBelow = 100.0f;

constexpr float kSmashWindowsAbove = 12.0f; // about 27 mph

enum Window { FrontLeft = 0, FrontRight = 1, RearLeft = 2, RearRight = 3, Windscreen = 6, RearWindow = 7 };

void smash_windows(Vehicle vehicle, float sideways, float forwards)
{
	auto smash = [&](Window window) { native::SMASH_VEHICLE_WINDOW(vehicle, window); };
	if (std::fabs(forwards) >= std::fabs(sideways))
	{
		smash(forwards > 0.0f ? Windscreen : RearWindow);
		return;
	}
	smash(sideways > 0.0f ? FrontRight : FrontLeft);
	smash(sideways > 0.0f ? RearRight : RearLeft);
}

float worn(float health, float loss)
{
	return std::min(health, std::max(health - loss, kLowestHealth)); // never repaired
}

} // namespace

void damage_from_crash(Vehicle hit, Vehicle by, float speed)
{
	const float force = speed * crash_damage();
	if (force <= 0.0f) return;

	// The point on its side nearest the other vehicle, as seen from the one hit
	Vector3 from = native::GET_ENTITY_COORDS(by, false);
	from = native::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(hit, from.x, from.y, from.z);
	Hash model = native::GET_ENTITY_MODEL(hit);
	Vector3 low, high;
	native::GET_MODEL_DIMENSIONS(model, &low, &high);
	if (high.x <= low.x || high.y <= low.y || high.z <= low.z) return;
	Vector3 point = make_vector(std::clamp(from.x, low.x, high.x), std::clamp(from.y, low.y, high.y),
	                            std::clamp(from.z, low.z, high.z));
	native::SET_VEHICLE_DAMAGE(hit, point.x, point.y, point.z, std::min(force * kDentPerSpeed, kMaxDent), kDentRadius, true);

	if (force > kSmashWindowsAbove && !native::IS_THIS_MODEL_A_BIKE(model))
		smash_windows(hit, point.x / high.x, point.y / high.y);

	const float loss = force * kHealthLossPerSpeed;
	native::SET_VEHICLE_BODY_HEALTH(hit, worn(native::GET_VEHICLE_BODY_HEALTH(hit), loss));
	float engine = worn(native::GET_VEHICLE_ENGINE_HEALTH(hit), loss);
	native::SET_VEHICLE_ENGINE_HEALTH(hit, engine);
	if (engine < kUndriveableBelow) native::SET_VEHICLE_UNDRIVEABLE(hit, true);
}
