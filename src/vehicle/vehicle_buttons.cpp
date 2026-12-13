#include "vehicle/vehicle_buttons.h"

#include "core/switches.h"
#include "core/natives.h"

#include <initializer_list>

namespace {

constexpr int kPlayerControls = 0, kFrontendControls = 2;

// These are also keys: X for duck and the up arrow for the phone.
constexpr int kDuck = 73, kPhoneSelect = 176; // A
constexpr int kPhone = 27;                    // D-pad up

// The left stick sideways, or A and D: together, then each way alone
constexpr int kSteer = 59, kSteerLeft = 63, kSteerRight = 64;

void disable(int control)
{
	for (int group : {kPlayerControls, kFrontendControls})
		native::DISABLE_CONTROL_ACTION(group, control, true);
}

} // namespace

VehicleButtons read_vehicle_buttons(bool driving, bool steerInAir)
{
	VehicleButtons buttons;
	if (!driving || !native::IS_PLAYER_CONTROL_ON(native::PLAYER_ID())) return buttons;

	if (switches::jump.on)
	{
		disable(kPhone);
		buttons.jumpPressed = native::IS_DISABLED_CONTROL_JUST_PRESSED(kPlayerControls, kPhone);
	}
	if (switches::boost.on)
	{
		disable(kDuck);
		disable(kPhoneSelect);
		buttons.boostHeld = native::IS_DISABLED_CONTROL_PRESSED(kPlayerControls, kDuck);
	}
	if (steerInAir)
	{
		for (int control : {kSteer, kSteerLeft, kSteerRight}) disable(control);
		buttons.airSteering = native::GET_DISABLED_CONTROL_NORMAL(kPlayerControls, kSteer);
	}
	return buttons;
}
