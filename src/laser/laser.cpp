#include "laser/laser.h"

#include "core/vectors.h"
#include "laser/laser_beam.h"
#include "laser/laser_fires.h"
#include "laser/laser_light.h"
#include "laser/laser_sound.h"
#include "world/throwing.h"

#include <unordered_map>

namespace {

// One that is still in the beam, and can be hit again, is only hit this often.
constexpr DWORD kHitAgainAfter = 1000;

constexpr float kKnockedBack = 7.0f, kKnockedUp = 3.0f; // people, in metres a second

std::unordered_map<Entity, DWORD> hitAgainAt;
bool fired = false; // this frame

void burn(Ped person, const Vector3 &direction)
{
	native::START_ENTITY_FIRE(person);
	Vector3 velocity = unit(level(direction)) * kKnockedBack;
	velocity.z = kKnockedUp;
	throw_into_air(person, velocity);
}

void affect(Entity hit, const Vector3 &direction)
{
	const Entity target = throwable(hit);
	if (!target || target == native::PLAYER_PED_ID()) return;
	const bool person = native::IS_ENTITY_A_PED(target);
	if (!person && native::IS_ENTITY_DEAD(target)) return; // a wreck
	const DWORD now = GetTickCount();
	const auto before = hitAgainAt.find(target);
	if (before != hitAgainAt.end() && now < before->second) return;
	hitAgainAt[target] = now + kHitAgainAfter;
	if (person)
		burn(target, direction);
	else
		native::EXPLODE_VEHICLE(target, true, false);
}

LaserBeam fire(int number, const LaserRay &ray, Entity from, int stoppedBy)
{
	LaserBeam beam = {number, ray.start, ray.start + ray.direction * kLaserRange, false};
	const Obstacle obstacle = first_in_way(beam.start, beam.end, stoppedBy, from);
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
