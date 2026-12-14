#include "player/super_run.h"

#include "core/line_test.h"
#include "core/settings.h"
#include "core/switches.h"
#include "core/vectors.h"
#include "player/fall_protection.h"
#include "player/falling.h"
#include "player/super_jump.h"

#include <algorithm>

namespace {

constexpr float kLegs = 1.15f;         // times normal. Much more looks silly, so the rest is sliding
constexpr float kNormalSprint = 7.0f;  // metres a second
constexpr float kAcceleration = 25.0f; // metres a second, each second
constexpr float kLongestFrame = 0.1f;  // seconds
constexpr DWORD kSafeAfter = 500;      // ms, after the last moment of running or falling

constexpr float kLookAhead = 0.1f;       // seconds
constexpr float kFeetBelowMiddle = 1.0f; // metres
constexpr float kDeepest = 1.0f;         // metres below the feet that still count as the ground
constexpr float kSteepest = 1.0f;        // metres up or down for each one ahead

float pace = 0.0f; // metres a second, or 0 when not running
DWORD safeUntil = 0;

bool sprinting(Ped player)
{
	return active(switches::superRun) && !super_jumping() && native::IS_PED_SPRINTING(player) && !native::IS_PED_IN_ANY_VEHICLE(player, true);
}

Obstacle ground_under(Ped player, const Vector3 &middle)
{
	return first_in_way(middle, middle - make_vector(0.0f, 0.0f, kFeetBelowMiddle + kDeepest), kMap | kVehicles | kObjects, player);
}

// Moves the player faster than the legs do, along the slope of the ground so as
// not to take off at every dip. In the air, or close to a wall, it does nothing.
void push(Ped player)
{
	const float seconds = std::clamp(native::GET_FRAME_TIME(), 0.001f, kLongestFrame);
	pace = std::min(std::max(pace, kNormalSprint) + kAcceleration * seconds, kNormalSprint * super_run_speed());
	const Vector3 middle = native::GET_ENTITY_COORDS(player, false);
	const Vector3 ahead = unit(level(native::GET_ENTITY_FORWARD_VECTOR(player)));
	const float distance = std::max(pace * kLookAhead, 1.0f);
	const Vector3 next = middle + ahead * distance;
	const Obstacle here = ground_under(player, middle);
	if (!here.found) return;
	if (first_in_way(middle, next, kMap | kVehicles | kObjects, player).found)
	{
		pace = 0.0f;
		return;
	}
	block_falling(player); // over bumps
	const Obstacle there = ground_under(player, next);
	float rise = native::GET_ENTITY_VELOCITY(player).z;
	if (there.found)
	{
		const float slope = (there.where.z - here.where.z) / distance;
		if (std::fabs(slope) <= kSteepest) rise = slope * pace;
	}
	set_velocity(player, make_vector(ahead.x * pace, ahead.y * pace, rise));
}

} // namespace

void update_super_run()
{
	const Ped player = native::PLAYER_PED_ID();
	const bool running = sprinting(player);
	if (running)
	{
		native::SET_PED_MOVE_RATE_OVERRIDE(player, kLegs);
		native::RESET_PLAYER_STAMINA(native::PLAYER_ID());
		push(player);
	}
	else
		pace = 0.0f;
	const DWORD now = GetTickCount();
	const bool ranOffEdge = now < safeUntil && native::IS_ENTITY_IN_AIR(player); // and hasn't landed yet
	if (!running && !ranOffEdge) return;
	safeUntil = now + kSafeAfter;
	protect_from_falls(kSafeAfter);
}
