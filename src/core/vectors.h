// Arithmetic on the game's vectors. x and y are level with the ground, z is up.
#pragma once

#include <algorithm>
#include <cmath>

#include "core/natives.h"

inline Vector3 make_vector(float x, float y, float z)
{
	Vector3 result = {};
	result.x = x;
	result.y = y;
	result.z = z;
	return result;
}

inline Vector3 operator+(const Vector3 &a, const Vector3 &b) { return make_vector(a.x + b.x, a.y + b.y, a.z + b.z); }
inline Vector3 operator-(const Vector3 &a, const Vector3 &b) { return make_vector(a.x - b.x, a.y - b.y, a.z - b.z); }
inline Vector3 operator*(const Vector3 &a, float by) { return make_vector(a.x * by, a.y * by, a.z * by); }
inline float dot(const Vector3 &a, const Vector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// At right angles to both
inline Vector3 cross(const Vector3 &a, const Vector3 &b)
{
	return make_vector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
inline float length(const Vector3 &a) { return std::sqrt(dot(a, a)); }
inline Vector3 unit(const Vector3 &a) { return a * (1.0f / std::max(length(a), 0.0001f)); }
inline Vector3 level(const Vector3 &a) { return make_vector(a.x, a.y, 0.0f); }

inline void set_velocity(Entity entity, const Vector3 &velocity)
{
	native::SET_ENTITY_VELOCITY(entity, velocity.x, velocity.y, velocity.z);
}

// In radians a second, around the world's axes
inline void set_spin(Entity entity, const Vector3 &spin)
{
	native::SET_ENTITY_ANGULAR_VELOCITY(entity, spin.x, spin.y, spin.z);
}

inline void stop_spinning(Entity entity)
{
	set_spin(entity, make_vector(0.0f, 0.0f, 0.0f));
}
