#include "vehicle/vehicle_buttons.h"

#include "core/switches.h"
#include "core/natives.h"

#include <initializer_list>

namespace {

constexpr int kPlayerControls = 0, kFrontendControls = 2;

// These are also keys: X for duck and the up arrow for the phone.
constexpr int kDuck = 73, kPhoneSelect = 176; // A
constexpr int kPhone = 27;                    // D-pad up

// D-pad right, or H: a tap switches the headlights, and holding it moves a
// convertible's roof.
constexpr int kHeadlights = 74, kRoof = 101;
constexpr DWORD kTapLasts = 200;

// The left stick sideways, or A and D: together, then each way alone
constexpr int kSteer = 59, kSteerLeft = 63, kSteerRight = 64;

void disable(int control)
{
	for (int group : {kPlayerControls, kFrontendControls})
		native::DISABLE_CONTROL_ACTION(group, control, true);
}

// A tap is left to the game, so that it still switches the headlights.
bool laser_held()
{
	static DWORD pressedAt = 0;
	static bool wasPressed = false;
	const DWORD now = GetTickCount();
	const bool pressed = native::IS_DISABLED_CONTROL_PRESSED(kPlayerControls, kHeadlights);
	if (pressed && !wasPressed) pressedAt = now;
	const bool held = now - pressedAt >= kTapLasts;
	// Also as it is let go, or the game could take that for a tap
	if (held && (pressed || wasPressed)) disable(kHeadlights);
	wasPressed = pressed;
	disable(kRoof);
	return pressed && held;
}

} // namespace

VehicleButtons read_vehicle_buttons(bool driving, bool steerInAir)
{
	VehicleButtons buttons;
	if (!driving || !native::IS_PLAYER_CONTROL_ON(native::PLAYER_ID())) return buttons;

	if (active(switches::jump))
	{
		disable(kPhone);
		buttons.jumpPressed = native::IS_DISABLED_CONTROL_JUST_PRESSED(kPlayerControls, kPhone);
	}
	if (active(switches::boost))
	{
		disable(kDuck);
		disable(kPhoneSelect);
		buttons.boostHeld = native::IS_DISABLED_CONTROL_PRESSED(kPlayerControls, kDuck);
	}
	if (active(switches::laser)) buttons.laserHeld = laser_held();
	if (steerInAir)
	{
		for (int control : {kSteer, kSteerLeft, kSteerRight}) disable(control);
		buttons.airSteering = native::GET_DISABLED_CONTROL_NORMAL(kPlayerControls, kSteer);
	}
	return buttons;
}
