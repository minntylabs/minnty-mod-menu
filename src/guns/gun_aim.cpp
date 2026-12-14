#include "guns/gun_aim.h"

#include "core/camera.h"
#include "core/vectors.h"
#include "world/line_of_fire.h"

#include <algorithm>

Obstacle under_crosshair(Ped player, float range, int kinds, Entity ignored)
{
	const Vector3 camera = native::GET_FINAL_RENDERED_CAM_COORD(), forward = camera_direction();
	// Level with the player, so as to miss anything between them and the camera
	const float toPlayer = std::max(dot(native::GET_ENTITY_COORDS(player, false) - camera, forward), 0.0f);
	const Vector3 from = camera + forward * toPlayer, to = from + forward * range;
	Obstacle found = first_shot(from, to, kinds, ignored);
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
