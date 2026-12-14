// A laser beam and what it does: blows up vehicles, burns people and knocks them
// back, and sets trees and wood on fire. What fires it decides where from and where to.
#pragma once

#include "core/line_test.h"

#include <vector>

constexpr float kLaserRange = 5000.0f; // metres, further than the game shows things

// What can stop it
constexpr int kStopsLaser = kMap | kVehicles | kPeople | kObjects, kLeavesToo = kStopsLaser | kLeaves;

struct LaserRay
{
	Vector3 start, direction; // the direction's length is 1
};

// Called every frame that it is firing, with at least one ray and at most two.
// They go through `from`, which is what or who they are fired by.
void fire_laser(const std::vector<LaserRay> &rays, Entity from, int stoppedBy);

// Called once a frame, whether firing or not, after any call to fire_laser.
void update_laser();
