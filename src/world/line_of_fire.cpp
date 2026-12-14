#include "world/line_of_fire.h"

#include "core/vectors.h"

#include <algorithm>
#include <utility>

namespace {

constexpr float kTrustedWithin = 8.0f; // metres. The game's test is exact, and works this close
constexpr float kLargest = 30.0f;      // metres, from the middle of anything to its furthest corner
constexpr int kMostEntities = 1024;

struct Line
{
	Vector3 from, direction; // the direction's length is 1
	float length;
};

float distance_from(const Line &line, const Vector3 &point)
{
	const float along = std::clamp(dot(point - line.from, line.direction), 0.0f, line.length);
	return length(line.from + line.direction * along - point);
}

// Narrows `enter` and `leave` to where the line is between two sides of a box.
// Returns false if it never is.
bool between_sides(float from, float to, float low, float high, float &enter, float &leave)
{
	const float change = to - from;
	if (std::fabs(change) < 0.0001f) return from >= low && from <= high;
	float first = (low - from) / change, second = (high - from) / change;
	if (first > second) std::swap(first, second);
	enter = std::max(enter, first);
	leave = std::min(leave, second);
	return enter <= leave;
}

// How far along the line the entity's box is, or -1 if it isn't in the way
float distance_to_box(const Line &line, Entity entity)
{
	const Vector3 end = line.from + line.direction * line.length;
	const Vector3 a = native::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(entity, line.from.x, line.from.y, line.from.z);
	const Vector3 b = native::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(entity, end.x, end.y, end.z);
	Vector3 low = {}, high = {};
	native::GET_MODEL_DIMENSIONS(native::GET_ENTITY_MODEL(entity), &low, &high);
	float enter = 0.0f, leave = 1.0f; // as fractions of the line
	const bool meets = between_sides(a.x, b.x, low.x, high.x, enter, leave) &&
		between_sides(a.y, b.y, low.y, high.y, enter, leave) && between_sides(a.z, b.z, low.z, high.z, enter, leave);
	return meets ? enter * line.length : -1.0f;
}

// Those in vehicles are behind its box, and the box of someone lying down is wrong.
bool standing(Ped person)
{
	return !native::IS_PED_IN_ANY_VEHICLE(person, false) && !native::IS_ENTITY_DEAD(person) && !native::IS_PED_RAGDOLL(person);
}

// Shortens the line to the nearest of them that is in its way, and returns that one
Entity nearest_on(Line &line, int kinds, Entity ignored)
{
	static int all[kMostEntities];
	Entity nearest = 0;
	auto look_at = [&](int count, bool people) {
		for (int i = 0; i < count; i++)
		{
			const Entity each = all[i];
			if (each == ignored || distance_from(line, native::GET_ENTITY_COORDS(each, false)) > kLargest) continue;
			const float distance = distance_to_box(line, each);
			if (distance < kTrustedWithin || distance >= line.length || (people && !standing(each))) continue;
			line.length = distance;
			nearest = each;
		}
	};
	if (kinds & kVehicles) look_at(shv::getAllVehicles(all, kMostEntities), false);
	if (kinds & kPeople) look_at(shv::getAllPeds(all, kMostEntities), true);
	return nearest;
}

} // namespace

Obstacle first_shot(const Vector3 &from, const Vector3 &to, int kinds, Entity ignored)
{
	const Obstacle exact = first_in_way(from, to, kinds, ignored);
	if (exact.found && exact.entity && (native::IS_ENTITY_A_VEHICLE(exact.entity) || native::IS_ENTITY_A_PED(exact.entity))) return exact;

	Line line = {from, unit(to - from), length((exact.found ? exact.where : to) - from)};
	const Entity entity = nearest_on(line, kinds, ignored);
	if (!entity) return exact;
	Obstacle result;
	result.found = true;
	result.where = from + line.direction * line.length;
	result.facing = line.direction * -1.0f;
	result.entity = entity;
	return result;
}
