// Finding the first thing in the way of a straight line through the world.
#pragma once

#include "core/natives.h"

struct Obstacle
{
	bool found = false;
	Vector3 where = {}, facing = {}; // the point, and which way its surface faces
	Hash material = 0;
	Entity entity = 0; // none if it is part of the map
};

// What can be in the way. Can be added together.
constexpr int kMap = 1, kVehicles = 2, kPeople = 4 | 8, kObjects = 16, kLeaves = 256;

Obstacle first_in_way(const Vector3 &from, const Vector3 &to, int kinds, Entity ignored);
