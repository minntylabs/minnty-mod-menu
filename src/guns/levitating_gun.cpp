// The gun's own shot is left alone, for its looks and sound.
#include "guns/levitating_gun.h"

#include "core/settings.h"
#include "core/vectors.h"
#include "guns/gun_aim.h"
#include "world/throwing.h"

namespace {

constexpr float kRange = 200.0f; // metres
constexpr float kVehiclesUp = 45.0f, kPeopleUp = 30.0f; // metres a second: about 100 m and 45 m high
constexpr int kStoppedBy = kMap | kVehicles | kPeople | kObjects;

void levitate(Entity hit, Ped player, Vehicle playersVehicle)
{
	const Entity target = throwable(hit);
	if (!target || target == player || target == playersVehicle) return;
	Vector3 velocity = native::GET_ENTITY_VELOCITY(target);
	velocity.z = (native::IS_ENTITY_A_PED(target) ? kPeopleUp : kVehiclesUp) * levitating_strength();
	throw_into_air(target, velocity);
}

} // namespace

void update_levitating_gun(Ped player, bool inHand)
{
	static bool wasShooting = false; // as one shot can last more than a frame
	const bool shooting = inHand && native::IS_PED_SHOOTING(player);
	if (shooting && !wasShooting)
	{
		const Vehicle vehicle = native::IS_PED_IN_ANY_VEHICLE(player, false) ? native::GET_VEHICLE_PED_IS_IN(player, false) : 0;
		levitate(under_crosshair(player, kRange, kStoppedBy, vehicle ? vehicle : player).entity, player, vehicle);
	}
	wasShooting = shooting;
}
