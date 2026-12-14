#include "laser/laser.h"

#include "core/line_test.h"
#include "core/vectors.h"
#include "laser/laser_aim.h"
#include "laser/laser_beam.h"
#include "laser/laser_fires.h"
#include "laser/laser_light.h"
#include "laser/laser_sound.h"

#include <unordered_map>
#include <vector>

namespace {

constexpr float kRange = 200.0f; // metres

// What stops it. People don't, and nor do leaves when it is aimed at a vehicle.
constexpr int kStoppedBy = kMap | kVehicles | kObjects;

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

LaserBeam fire(int number, Vehicle vehicle, const Vector3 &start, const Vector3 &direction, int stoppedBy)
{
	LaserBeam beam = {number, start, start + direction * kRange, false};
	const Obstacle obstacle = first_in_way(beam.start, beam.end, stoppedBy, vehicle);
	if (!obstacle.found) return beam;
	beam.end = obstacle.where;
	beam.landed = true;
	explode(obstacle.entity);
	set_alight(obstacle);
	return beam;
}

} // namespace

void update_laser(Vehicle vehicle, bool held)
{
	update_laser_fires();
	if (!vehicle || !held)
	{
		exploded.clear();
		forget_laser_target();
		return;
	}
	keep_laser_sounding();
	const Vehicle target = laser_target(vehicle, kRange);
	const Vector3 forward = native::GET_ENTITY_FORWARD_VECTOR(vehicle);
	std::vector<LaserBeam> beams;
	for (const Vector3 &start : headlights(vehicle))
	{
		const Vector3 direction = target ? unit(middle_of(target) - start) : forward;
		beams.push_back(fire(static_cast<int>(beams.size()), vehicle, start, direction, target ? kStoppedBy : kStoppedBy | kLeaves));
	}
	for (const LaserBeam &beam : beams) draw_laser_beam(beam);
	cast_laser_light(vehicle, beams);
}
