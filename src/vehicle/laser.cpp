#include "vehicle/laser.h"

#include "core/vectors.h"
#include "vehicle/laser_beam.h"
#include "vehicle/laser_sound.h"

#include <unordered_map>
#include <vector>

namespace {

constexpr float kRange = 200.0f; // metres

// What stops it: the ground and buildings, vehicles, and objects. Not people.
constexpr int kStoppedBy = 1 | 2 | 16;
constexpr int kUsualOptions = 7;
constexpr int kTestDone = 2;

// One that can't be blown up is tried again only this often.
constexpr DWORD kExplodeAgainAfter = 1000;

std::unordered_map<Vehicle, DWORD> exploded; // and when they may be again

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

void explode(Entity hit)
{
	if (!hit || !native::DOES_ENTITY_EXIST(hit) || !native::IS_ENTITY_A_VEHICLE(hit) || native::IS_ENTITY_DEAD(hit)) return;
	if (native::IS_THIS_MODEL_A_TRAIN(native::GET_ENTITY_MODEL(hit))) return;
	const DWORD now = GetTickCount();
	auto before = exploded.find(hit);
	if (before != exploded.end() && now < before->second) return;
	exploded[hit] = now + kExplodeAgainAfter;
	native::EXPLODE_VEHICLE(hit, true, false);
}

void fire(int number, Vehicle vehicle, const Vector3 &start, const Vector3 &direction)
{
	LaserBeam beam = {number, start, start + direction * kRange, false};
	const int test = native::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(
		start.x, start.y, start.z, beam.end.x, beam.end.y, beam.end.z, kStoppedBy, vehicle, kUsualOptions);
	int hit = 0;
	Vector3 where = {}, facing = {};
	Entity entity = 0;
	if (native::GET_SHAPE_TEST_RESULT(test, &hit, &where, &facing, &entity) == kTestDone && hit)
	{
		beam.end = where;
		beam.landed = true;
		explode(entity);
	}
	draw_laser_beam(beam);
}

} // namespace

void update_laser(Vehicle vehicle, bool held)
{
	if (!vehicle || !held)
	{
		exploded.clear();
		return;
	}
	keep_laser_sounding();
	const Vector3 direction = native::GET_ENTITY_FORWARD_VECTOR(vehicle);
	int number = 0;
	for (const Vector3 &start : headlights(vehicle)) fire(number++, vehicle, start, direction);
}
