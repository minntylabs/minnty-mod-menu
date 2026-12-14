#include "laser/laser_aim.h"

#include "core/line_test.h"
#include "core/settings.h"
#include "core/vectors.h"
#include "vehicle/nearby.h"

#include <algorithm>
#include <unordered_map>
#include <vector>

namespace {

constexpr float kRadiansPerDegree = 3.14159265f / 180.0f;

// Long enough on each for the beam to be seen there before it moves on
constexpr DWORD kStayFor = 200;
// One that survived that, as some can't be destroyed, then gives way to others.
constexpr DWORD kLastChoiceFor = 2000;
constexpr std::size_t kMostTested = 8; // for being behind something, in a frame

struct Aim
{
	Vehicle target = 0;
	DWORD stayUntil = 0;
	std::unordered_map<Vehicle, DWORD> lastChoiceUntil;
} aim;

struct Candidate
{
	Vehicle vehicle;
	bool lastChoice;
	float distance;
};

bool in_front(const Vector3 &from, const Vector3 &forward, Vehicle other)
{
	const Vector3 towards = middle_of(other) - from;
	return dot(towards, forward) > length(towards) * std::cos(laser_aim_angle() * kRadiansPerDegree);
}

bool in_view(Vehicle vehicle, const Vector3 &from, Vehicle other)
{
	const Obstacle obstacle = first_in_way(from, middle_of(other), kMap | kVehicles | kObjects, vehicle);
	return !obstacle.found || obstacle.entity == other;
}

std::vector<Candidate> candidates(Vehicle vehicle, const Vector3 &from, const Vector3 &forward, float range, DWORD now)
{
	std::vector<Candidate> found;
	for (Vehicle other : vehicles_near(vehicle, range))
	{
		if (native::IS_ENTITY_DEAD(other) || !in_front(from, forward, other)) continue;
		const auto survived = aim.lastChoiceUntil.find(other);
		const bool lastChoice = survived != aim.lastChoiceUntil.end() && now < survived->second;
		found.push_back({other, lastChoice, length(middle_of(other) - from)});
	}
	std::sort(found.begin(), found.end(), [](const Candidate &a, const Candidate &b) {
		return a.lastChoice != b.lastChoice ? b.lastChoice : a.distance < b.distance;
	});
	return found;
}

} // namespace

Vector3 middle_of(Vehicle vehicle)
{
	Vector3 low = {}, high = {};
	native::GET_MODEL_DIMENSIONS(native::GET_ENTITY_MODEL(vehicle), &low, &high);
	const Vector3 middle = (low + high) * 0.5f;
	return native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(vehicle, middle.x, middle.y, middle.z);
}

Vehicle laser_target(Vehicle vehicle, float range)
{
	if (laser_aim_angle() <= 0.0f) return 0;
	const DWORD now = GetTickCount();
	const Vector3 from = middle_of(vehicle), forward = native::GET_ENTITY_FORWARD_VECTOR(vehicle);
	if (aim.target)
	{
		const bool exists = native::DOES_ENTITY_EXIST(aim.target);
		if (exists && now < aim.stayUntil && in_front(from, forward, aim.target)) return aim.target;
		if (exists && !native::IS_ENTITY_DEAD(aim.target)) aim.lastChoiceUntil[aim.target] = now + kLastChoiceFor;
		aim.target = 0;
	}

	std::vector<Candidate> found = candidates(vehicle, from, forward, range, now);
	if (found.size() > kMostTested) found.resize(kMostTested);
	for (const Candidate &each : found)
	{
		if (!in_view(vehicle, from, each.vehicle)) continue;
		aim.target = each.vehicle;
		aim.stayUntil = now + kStayFor;
		break;
	}
	return aim.target;
}

void forget_laser_target()
{
	aim = Aim();
}
