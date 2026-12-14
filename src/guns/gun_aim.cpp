#include "guns/gun_aim.h"

#include "core/vectors.h"

#include <algorithm>

Vector3 camera_direction()
{
	constexpr float kRadiansPerDegree = 3.14159265f / 180.0f;
	const Vector3 turned = native::GET_FINAL_RENDERED_CAM_ROT() * kRadiansPerDegree;
	const float level = std::cos(turned.x);
	return make_vector(-std::sin(turned.z) * level, std::cos(turned.z) * level, std::sin(turned.x));
}

Obstacle under_crosshair(Ped player, float range, int kinds, Entity ignored)
{
	const Vector3 camera = native::GET_FINAL_RENDERED_CAM_COORD(), forward = camera_direction();
	// Level with the player, so as to miss anything between them and the camera
	const float toPlayer = std::max(dot(native::GET_ENTITY_COORDS(player, false) - camera, forward), 0.0f);
	const Vector3 from = camera + forward * toPlayer, to = from + forward * range;
	Obstacle found = first_in_way(from, to, kinds, ignored);
	if (!found.found) found.where = to;
	return found;
}

Vector3 muzzle(Ped player)
{
	const Entity gun = native::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(player);
	if (!gun) return native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(player, 0.2f, 0.6f, 0.5f);
	const int bone = native::GET_ENTITY_BONE_INDEX_BY_NAME(gun, "gun_muzzle");
	return bone != -1 ? native::GET_WORLD_POSITION_OF_ENTITY_BONE(gun, bone) : native::GET_ENTITY_COORDS(gun, false);
}
