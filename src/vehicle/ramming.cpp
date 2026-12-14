// The game offers no way to change a vehicle's mass. Instead, when the player's
// vehicle touches another, that one is damaged and thrown aside, and the player's
// gets back most of the velocity it had before they met.
#include "vehicle/ramming.h"

#include "vehicle/crash_damage.h"
#include "core/switches.h"
#include "core/settings.h"
#include "core/vectors.h"

#include <algorithm>
#include <unordered_map>
#include <vector>

namespace {

constexpr int kMaxVehicles = 1024;
constexpr float kNearby = 40.0f; // metres, between the vehicles' centres

// Below this, about 15 mph, the game's own collision is left alone.
constexpr float kMinClosingSpeed = 7.0f;

// How the other vehicle is thrown, as multiples of the closing speed
constexpr float kThrowAway = 0.25f, kThrowSideways = 0.125f, kThrowUp = 0.15f;
constexpr float kMaxThrowUp = 25.0f, kMaxThrowLevel = 120.0f;

// A collision can act over several frames, so the course is held for a moment.
constexpr DWORD kHoldCourseFor = 150;
constexpr float kMaxClimb = 1.5f; // while holding it, so as not to ride up and over
constexpr DWORD kThrowAgainAfter = 500;

// A collision may already show in the speeds by the time it is noticed, so
// speeds are taken from 50 to 100 ms earlier.
constexpr DWORD kSnapshotEvery = 50;
constexpr DWORD kStaleAfter = 250;

using Velocities = std::unordered_map<Vehicle, Vector3>;

struct Ramming
{
	Vehicle vehicle = 0;
	DWORD lastUpdate = 0;
	Velocities older, newer;
	DWORD newerTaken = 0;
	std::unordered_map<Vehicle, DWORD> thrown; // and when they may be thrown again
	Vector3 course = {};
	DWORD holdUntil = 0;
} ramming;

bool ramming_on()
{
	return switches::knockAside.on || switches::extraChaos.on;
}

float throw_strength()
{
	return switches::extraChaos.on ? chaos_strength() : ram_strength();
}

float speed_loss()
{
	return switches::extraChaos.on ? chaos_speed_loss() : crash_speed_loss();
}

std::vector<Vehicle> vehicles_near(Vehicle vehicle)
{
	static int all[kMaxVehicles];
	int count = shv::getAllVehicles(all, kMaxVehicles);
	Vector3 here = native::GET_ENTITY_COORDS(vehicle, false);
	std::vector<Vehicle> found;
	for (int i = 0; i < count; i++)
		if (all[i] != vehicle && length(native::GET_ENTITY_COORDS(all[i], false) - here) < kNearby &&
			!native::IS_THIS_MODEL_A_TRAIN(native::GET_ENTITY_MODEL(all[i])))
			found.push_back(all[i]);
	return found;
}

Vector3 earlier_velocity(Vehicle vehicle)
{
	auto found = ramming.older.find(vehicle);
	return found != ramming.older.end() ? found->second : native::GET_ENTITY_VELOCITY(vehicle);
}

void take_snapshot(Vehicle vehicle, const std::vector<Vehicle> &others, DWORD now)
{
	if (now - ramming.newerTaken < kSnapshotEvery) return;
	ramming.older = std::move(ramming.newer);
	ramming.newer.clear();
	ramming.newer[vehicle] = native::GET_ENTITY_VELOCITY(vehicle);
	for (Vehicle other : others)
		ramming.newer[other] = native::GET_ENTITY_VELOCITY(other);
	ramming.newerTaken = now;
}

// Throws `other` if the two met fast enough. Returns how fast, or 0 if too slowly.
float throw_aside(Vehicle vehicle, const Vector3 &course, Vehicle other)
{
	Vector3 away = level(native::GET_ENTITY_COORDS(other, false) - native::GET_ENTITY_COORDS(vehicle, false));
	float distance = length(away);
	if (distance < 0.1f) return 0.0f; // one on top of the other
	away = away * (1.0f / distance);

	float closing = dot(course - earlier_velocity(other), away);
	if (closing < kMinClosingSpeed) return 0.0f;

	// To whichever side of the player's course it is already on
	Vector3 sideways = make_vector(-away.y, away.x, 0.0f);
	if (course.x * away.y - course.y * away.x < 0.0f) sideways = sideways * -1.0f;

	float force = closing * throw_strength();
	// Faster than the player's vehicle, or the two would meet again at once
	Vector3 velocity = away * (std::max(dot(course, away), 0.0f) + force * kThrowAway) + sideways * (force * kThrowSideways);
	float speed = length(velocity);
	if (speed > kMaxThrowLevel) velocity = velocity * (kMaxThrowLevel / speed);
	velocity.z = std::min(force * kThrowUp, kMaxThrowUp);
	set_velocity(other, velocity);
	return closing;
}

// Hitting something parked, or going the same way, costs the normal loss. The
// faster it was coming the other way the more it costs, up to twice as much.
Vector3 slowed(const Vector3 &course, float closing)
{
	float speed = length(course);
	if (speed < 0.1f) return course;
	float loss = speed_loss() * std::clamp(closing / speed, 1.0f, 2.0f);
	return course * (1.0f - loss);
}

void hold_course(Vehicle vehicle)
{
	Vector3 velocity = ramming.course;
	// Falling is left to the game, so as not to be driven into the ground.
	velocity.z = std::min(native::GET_ENTITY_VELOCITY(vehicle).z, std::max(ramming.course.z, 0.0f) + kMaxClimb);
	set_velocity(vehicle, velocity);
	stop_spinning(vehicle);
}

} // namespace

void update_ramming(Vehicle vehicle)
{
	DWORD now = GetTickCount();
	if (!ramming_on() || vehicle != ramming.vehicle || now - ramming.lastUpdate > kStaleAfter)
		ramming = Ramming();
	if (!ramming_on() || !vehicle) return;
	ramming.vehicle = vehicle;
	ramming.lastUpdate = now;

	std::vector<Vehicle> others = vehicles_near(vehicle);
	// Speeds from before the last collision would undo the loss from it.
	Vector3 course = now < ramming.holdUntil ? ramming.course : earlier_velocity(vehicle);
	for (Vehicle other : others)
	{
		auto thrown = ramming.thrown.find(other);
		if (thrown != ramming.thrown.end() && now < thrown->second) continue;
		if (!native::IS_ENTITY_TOUCHING_ENTITY(vehicle, other)) continue;
		float closing = throw_aside(vehicle, course, other);
		if (closing <= 0.0f) continue;
		damage_from_crash(other, vehicle, closing);
		course = slowed(course, closing);
		ramming.thrown[other] = now + kThrowAgainAfter;
		ramming.course = course;
		ramming.holdUntil = now + kHoldCourseFor;
	}
	if (now < ramming.holdUntil) hold_course(vehicle);
	take_snapshot(vehicle, others, now);
}

void release_course()
{
	ramming.holdUntil = 0;
}
