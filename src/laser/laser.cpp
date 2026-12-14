#include "laser/laser.h"

#include "core/vectors.h"
#include "laser/laser_beam.h"
#include "laser/laser_fires.h"
#include "laser/laser_light.h"
#include "laser/laser_sound.h"
#include "world/line_of_fire.h"
#include "world/throwing.h"

#include <algorithm>
#include <unordered_map>

namespace {

// One that is still in the beam, and can be hit again, is only hit this often.
constexpr DWORD kHitAgainAfter = 1000;

// How hard things are thrown, in metres a second. Less than by the levitating gun.
struct Push
{
	float back, up;
};
constexpr Push kPushPerson = {14.0f, 5.0f}, kPushVehicle = {20.0f, 6.0f};

std::unordered_map<Entity, DWORD> hitAgainAt;
bool fired = false; // this frame

void throw_back(Entity target, const Vector3 &direction, const Push &push)
{
	const Vector3 back = unit(level(direction));
	// On top of its own speed, if it was already going that way
	const float already = std::max(dot(native::GET_ENTITY_VELOCITY(target), back), 0.0f);
	Vector3 velocity = back * (already + push.back);
	velocity.z = push.up;
	throw_into_air(target, velocity);
}

void affect(Entity hit, const Vector3 &direction)
{
	const Entity target = throwable(hit);
	if (!target || target == native::PLAYER_PED_ID()) return;
	const bool person = native::IS_ENTITY_A_PED(target);
	const DWORD now = GetTickCount();
	const auto before = hitAgainAt.find(target);
	if (before != hitAgainAt.end() && now < before->second) return;
	hitAgainAt[target] = now + kHitAgainAfter;
	if (person)
		native::START_ENTITY_FIRE(target);
	else if (!native::IS_ENTITY_DEAD(target)) // or it is a wreck, and is only thrown
		native::EXPLODE_VEHICLE(target, true, false);
	throw_back(target, direction, person ? kPushPerson : kPushVehicle);
}

LaserBeam fire(int number, const LaserRay &ray, Entity from, int stoppedBy)
{
	LaserBeam beam = {number, ray.start, ray.start + ray.direction * kLaserRange, false};
	const Obstacle obstacle = first_shot(beam.start, beam.end, stoppedBy, from);
	if (!obstacle.found) return beam;
	beam.end = obstacle.where;
	beam.landed = true;
	affect(obstacle.entity, ray.direction);
	set_alight(obstacle);
	return beam;
}

} // namespace

void fire_laser(const std::vector<LaserRay> &rays, Entity from, int stoppedBy)
{
	fired = true;
	keep_laser_sounding();
	std::vector<LaserBeam> beams;
	for (const LaserRay &ray : rays) beams.push_back(fire(static_cast<int>(beams.size()), ray, from, stoppedBy));
	for (const LaserBeam &beam : beams) draw_laser_beam(beam);
	cast_laser_light(beams);
}

void update_laser()
{
	update_laser_fires();
	if (!fired) hitAgainAt.clear();
	fired = false;
}
