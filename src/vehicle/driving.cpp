#include "vehicle/driving.h"

#include "core/natives.h"
#include "vehicle/air_steering.h"
#include "laser/headlight_laser.h"
#include "vehicle/launch.h"
#include "vehicle/nitro.h"
#include "vehicle/ramming.h"
#include "vehicle/vehicle_buttons.h"

namespace {

constexpr int kDriversSeat = -1;

Vehicle driven_car_or_motorbike()
{
	Ped ped = native::PLAYER_PED_ID();
	if (!native::IS_PED_IN_ANY_VEHICLE(ped, false)) return 0;
	Vehicle vehicle = native::GET_VEHICLE_PED_IS_IN(ped, false);
	if (!vehicle || native::GET_PED_IN_VEHICLE_SEAT(vehicle, kDriversSeat) != ped) return 0;
	Hash model = native::GET_ENTITY_MODEL(vehicle);
	bool suitable = native::IS_THIS_MODEL_A_CAR(model) || native::IS_THIS_MODEL_A_BIKE(model) ||
		native::IS_THIS_MODEL_A_QUADBIKE(model);
	return suitable ? vehicle : 0;
}

} // namespace

void update_driving()
{
	Vehicle vehicle = driven_car_or_motorbike();
	VehicleButtons buttons = read_vehicle_buttons(vehicle != 0, in_launched_jump(vehicle));
	update_ramming(vehicle); // first, as it may put back an earlier speed
	update_nitro(vehicle, buttons.boostHeld);
	update_launch(vehicle, buttons.jumpPressed);
	update_air_steering(in_launched_jump(vehicle) ? vehicle : 0, buttons.airSteering);
	update_headlight_laser(vehicle, buttons.laserHeld);
}
