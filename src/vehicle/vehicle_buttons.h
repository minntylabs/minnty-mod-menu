// What the controller's buttons do in cars and on motorbikes, where they differ
// from the game: A boosts, D-pad up jumps instead of opening the phone,
// the left stick steers during such a jump, and holding D-pad right fires the laser.
#pragma once

struct VehicleButtons
{
	bool boostHeld = false;
	bool jumpPressed = false; // only in the frame it goes down
	bool laserHeld = false;
	float airSteering = 0.0f; // from -1, full left, to 1, full right
};

// Called once a frame, as it takes the buttons away from the game for that frame.
// `driving` is whether the player is driving a car or motorbike, and
// `steerInAir` whether to take the steering too, which would roll it in the air.
VehicleButtons read_vehicle_buttons(bool driving, bool steerInAir);
