#include "vehicle/protection.h"

#include "core/natives.h"
#include "core/switches.h"
#include "core/while_on.h"
#include "vehicle/showroom.h"

namespace {

constexpr int kCanFlyThroughWindscreen = 32;
constexpr int kKnockedOffNormally = 0, kNeverKnockedOff = 1;

Vehicle protectedVehicle = 0;
WhileOn seatBelt;

void protect(Vehicle vehicle, bool on)
{
	native::SET_ENTITY_INVINCIBLE(vehicle, on);
	native::SET_ENTITY_PROOFS(vehicle, on, on, on, on, on, on, on, on);
	native::SET_VEHICLE_TYRES_CAN_BURST(vehicle, !on);
	native::SET_VEHICLE_WHEELS_CAN_BREAK(vehicle, !on);
	native::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(vehicle, !on);
}

// Only the vehicle the player is in: the last one becomes ordinary again.
void update_vehicle(Ped ped)
{
	Vehicle vehicle = (active(switches::vehicleInvincible) || showroom_open()) && native::IS_PED_IN_ANY_VEHICLE(ped, false)
		? native::GET_VEHICLE_PED_IS_IN(ped, false) : 0;
	if (protectedVehicle && protectedVehicle != vehicle && native::DOES_ENTITY_EXIST(protectedVehicle))
		protect(protectedVehicle, false);
	protectedVehicle = vehicle;
	if (vehicle) protect(vehicle, true);
}

} // namespace

void update_protection()
{
	Ped ped = native::PLAYER_PED_ID();
	update_vehicle(ped);
	seatBelt.update(active(switches::seatBelt), [ped](bool on) {
		native::SET_PED_CONFIG_FLAG(ped, kCanFlyThroughWindscreen, !on);
		native::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(ped, on ? kNeverKnockedOff : kKnockedOffNormally);
	});
}
