// Throwing vehicles and people through the air.
#pragma once

#include "core/natives.h"

// What to throw when `hit` is hit: for someone in a vehicle, or on a motorbike,
// that is the vehicle. 0 if it can't be thrown, as with trains and objects.
Entity throwable(Entity hit);

// Gives it this velocity, in metres a second. It must have come from throwable().
void throw_into_air(Entity entity, const Vector3 &velocity);

// Called once a frame.
void update_throwing();
