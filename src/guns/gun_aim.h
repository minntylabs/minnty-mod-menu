// Where the gun in the player's hand is, and what it points at.
#pragma once

#include "core/line_test.h"

Vector3 camera_direction();

// The first thing under the crosshair, up to `range` metres beyond the player. If
// there is none, `where` is the furthest point. Goes through `ignored`.
Obstacle under_crosshair(Ped player, float range, int kinds, Entity ignored);

// The end of the barrel
Vector3 muzzle(Ped player);
