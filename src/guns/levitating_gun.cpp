// The game makes this gun wait a second or two between shots, and has no script
// function to change that. So on foot its own shots are blocked, and the same shot is
// fired by script whenever the trigger asks for it. From a vehicle the gun's own
// shots are used, with their wait.
#include "guns/levitating_gun.h"

#include "core/random.h"
#include "core/settings.h"
#include "core/vectors.h"
#include "guns/gun_aim.h"
#include "guns/trigger.h"
#include "world/throwing.h"

namespace {

constexpr float kRange = 200.0f; // metres
constexpr float kVehicleSpeed = 45.0f, kPersonSpeed = 30.0f; // metres a second
constexpr int kStoppedBy = kMap | kVehicles | kPeople | kObjects;

// In degrees. Any lower, and the ground would soon stop it.
constexpr float kMostSideways = 90.0f, kLeastUp = 10.0f, kMostUp = 90.0f;
constexpr float kRadiansPerDegree = 3.14159265f / 180.0f;

constexpr DWORD kRepeatEvery = 200;   // ms, while the trigger is held. Each new pull fires at once
constexpr DWORD kRaisedWithin = 700;  // ms, for a quick pull to fire once the gun is up
constexpr DWORD kStaysRaised = 500;   // ms, so that quick pulls don't lower it in between

// Away from the player, but turned at random to either side and upwards
Vector3 random_direction_away(const Vector3 &from, const Vector3 &target)
{
	const Vector3 away = unit(level(target - from)), right = make_vector(away.y, -away.x, 0.0f);
	const float sideways = random_between(-kMostSideways, kMostSideways) * kRadiansPerDegree;
	const float up = random_between(kLeastUp, kMostUp) * kRadiansPerDegree;
	Vector3 direction = (away * std::cos(sideways) + right * std::sin(sideways)) * std::cos(up);
	direction.z = std::sin(up);
	return direction;
}

void levitate(Entity hit, Ped player, Vehicle playersVehicle)
{
	const Entity target = throwable(hit);
	if (!target || target == player || target == playersVehicle) return;
	const float speed = (native::IS_ENTITY_A_PED(target) ? kPersonSpeed : kVehicleSpeed) * levitating_strength();
	throw_into_air(target, random_direction_away(native::GET_ENTITY_COORDS(player, false), native::GET_ENTITY_COORDS(target, false)) * speed);
}

void shoot(Ped player, Hash gun)
{
	const Obstacle aimedAt = under_crosshair(player, kRange, kStoppedBy, player);
	constexpr int kDamage = 1;
	native::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(muzzle(player), aimedAt.where, kDamage, gun, player);
	levitate(aimedAt.entity, player, 0);
}

void update_on_foot(Ped player, Hash gun)
{
	static bool wasHeld = false;
	static DWORD wantedUntil = 0, raisedUntil = 0, nextShot = 0;
	const DWORD now = GetTickCount();
	block_own_shots();
	const bool held = trigger_held();
	if (held && !wasHeld)
	{
		wantedUntil = now + kRaisedWithin;
		nextShot = now;
	}
	wasHeld = held;

	const bool wanted = held || now < wantedUntil;
	if (!wanted && now >= raisedUntil) return;
	if (!raise_gun(player) || !wanted || now < nextShot) return;
	shoot(player, gun);
	wantedUntil = 0;
	nextShot = now + kRepeatEvery;
	raisedUntil = now + kStaysRaised;
}

void update_in_vehicle(Ped player)
{
	static bool wasShooting = false; // as one shot can last more than a frame
	const bool shooting = native::IS_PED_SHOOTING(player);
	if (shooting && !wasShooting)
	{
		const Vehicle vehicle = native::GET_VEHICLE_PED_IS_IN(player, false);
		levitate(under_crosshair(player, kRange, kStoppedBy, vehicle).entity, player, vehicle);
	}
	wasShooting = shooting;
}

} // namespace

void update_levitating_gun(Ped player, Hash gun)
{
	if (native::IS_PED_IN_ANY_VEHICLE(player, false))
		update_in_vehicle(player);
	else if (!native::IS_PED_IN_ANY_VEHICLE(player, true)) // nor getting in
		update_on_foot(player, gun);
}
