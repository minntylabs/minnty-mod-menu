#include "player/super_jump.h"

#include "core/camera.h"
#include "core/line_test.h"
#include "core/settings.h"
#include "core/switches.h"
#include "core/vectors.h"
#include "player/fall_protection.h"
#include "player/jump_pose.h"
#include "player/parachute.h"

#include <algorithm>
#include <initializer_list>

namespace {

constexpr int kPlayerControls = 0;
constexpr int kJump = 22;                          // X, or the space bar
constexpr int kReload = 45, kDuck = 36;            // B, and left Ctrl, for coming down
constexpr int kPunch = 140, kPunchToo = 263;       // B as well, or R
constexpr int kMoveSideways = 30, kMoveAhead = 31; // the left stick, or A and D, and W and S

constexpr float kGravity = 9.8f;       // metres a second, each second
constexpr float kAcceleration = 30.0f; // the same, with the stick fully over
constexpr float kLeastStick = 0.15f;
constexpr float kTurnRate = 540.0f;    // degrees a second, to face the way the stick points
constexpr float kLongestFrame = 0.1f;  // seconds
constexpr float kDegreesPerRadian = 180.0f / 3.14159265f;

constexpr float kFastestFall = 60.0f;  // metres a second

constexpr DWORD kRiseHeldFor = 150; // ms. Until then, touching the ground doesn't count
constexpr DWORD kSafeAfterLanding = 500;
constexpr DWORD kHeldAfterLanding = 200; // so as not to slide

constexpr float kFeetBelowMiddle = 1.0f; // metres
constexpr float kLanded = 0.15f, kLandedIfTouching = 0.4f; // metres from the feet to the ground

// For landing on something that the test for the ground misses, such as a narrow edge
constexpr float kStill = 0.5f; // metres a second
constexpr DWORD kLandedIfStillFor = 250;

struct Jump
{
	bool going = false;
	Vector3 travel = {}; // level with the ground, in metres a second
	float rise = 0.0f;   // the same, upwards
	bool diving = false; // straight down, until landing or another jump
	DWORD startedAt = 0, lastMoved = 0;
} jump;

DWORD heldUntil = 0; // after landing

bool on_foot(Ped player)
{
	return native::IS_PLAYER_CONTROL_ON(native::PLAYER_ID()) && !native::IS_ENTITY_DEAD(player) && !native::IS_PED_IN_ANY_VEHICLE(player, true);
}

bool parachute_open(Ped player)
{
	constexpr int kOpening = 1, kOpen = 2;
	const int state = native::GET_PED_PARACHUTE_STATE(player);
	return state == kOpening || state == kOpen;
}

// Where the game needs the button, or the player's movements, for something else
bool busy(Ped player)
{
	return native::IS_PED_CLIMBING(player) || native::IS_PED_VAULTING(player) || native::IS_PED_SWIMMING(player) || parachute_open(player);
}

// The game's own jump is blocked, as it can't be done in the air or for a few
// seconds after landing.
bool jump_pressed()
{
	static bool wasHeld = false;
	native::DISABLE_CONTROL_ACTION(kPlayerControls, kJump, true);
	const bool held = native::IS_DISABLED_CONTROL_PRESSED(kPlayerControls, kJump);
	const bool pressed = held && !wasHeld;
	wasHeld = held;
	return pressed;
}

// Ducking is also on the left stick, and reloading on R, so each is only for one.
bool dive_pressed()
{
	for (int control : {kReload, kDuck, kPunch, kPunchToo}) native::DISABLE_CONTROL_ACTION(kPlayerControls, control, true);
	return native::IS_DISABLED_CONTROL_JUST_PRESSED(kPlayerControls, native::IS_USING_KEYBOARD_AND_MOUSE() ? kDuck : kReload);
}

void block_walking()
{
	for (int control : {kMoveSideways, kMoveAhead}) native::DISABLE_CONTROL_ACTION(kPlayerControls, control, true);
}

// Where the left stick points, as seen by the camera. Its length is at most 1.
Vector3 stick_direction()
{
	block_walking();
	const Vector3 ahead = unit(level(camera_direction())), right = make_vector(ahead.y, -ahead.x, 0.0f);
	const Vector3 stick = right * native::GET_DISABLED_CONTROL_NORMAL(kPlayerControls, kMoveSideways) -
		ahead * native::GET_DISABLED_CONTROL_NORMAL(kPlayerControls, kMoveAhead); // forwards is negative
	const float pushed = length(stick);
	if (pushed < kLeastStick) return make_vector(0.0f, 0.0f, 0.0f);
	return pushed > 1.0f ? unit(stick) : stick;
}

void turn_towards(Ped player, const Vector3 &direction, float seconds)
{
	const float wanted = std::atan2(-direction.x, direction.y) * kDegreesPerRadian;
	const float heading = native::GET_ENTITY_HEADING(player);
	const float most = kTurnRate * seconds;
	const float turn = std::clamp(std::remainder(wanted - heading, 360.0f), -most, most);
	native::SET_ENTITY_HEADING(player, std::remainder(heading + turn, 360.0f));
}

void start_jump(Ped player)
{
	if (!jump.going)
	{
		jump.travel = level(native::GET_ENTITY_VELOCITY(player));
		if (native::IS_PED_RAGDOLL(player)) native::CLEAR_PED_TASKS_IMMEDIATELY(player);
	}
	put_parachute_away(player);
	jump.going = true;
	jump.diving = false;
	jump.rise = std::sqrt(2.0f * kGravity * super_jump_height());
	jump.startedAt = jump.lastMoved = GetTickCount();
	heldUntil = 0;
}

void start_dive()
{
	jump.diving = true;
	jump.lastMoved = GetTickCount();
}

// In case the game has started it all the same, such as with a reserve parachute
// or when jumping out of a skydive
void stop_skydiving(Ped player)
{
	if (!native::IS_PED_IN_PARACHUTE_FREE_FALL(player)) return;
	native::CLEAR_PED_TASKS_IMMEDIATELY(player);
	drop_jump_pose(player); // so that it is taken up again at once
}

// From the feet. Only looks as far as is needed to land this frame or the next.
float height_above_ground(Ped player, float seconds)
{
	const float furthest = kLandedIfTouching + std::max(-jump.rise, 0.0f) * seconds * 2.0f;
	const Vector3 middle = native::GET_ENTITY_COORDS(player, false);
	const Vector3 below = middle - make_vector(0.0f, 0.0f, kFeetBelowMiddle + furthest);
	const Obstacle ground = first_in_way(middle, below, kMap | kVehicles | kObjects, player);
	return ground.found ? middle.z - ground.where.z - kFeetBelowMiddle : furthest + 1.0f;
}

void steer(Ped player, float seconds)
{
	const Vector3 stick = stick_direction();
	if (jump.diving)
	{
		jump.travel = make_vector(0.0f, 0.0f, 0.0f);
		jump.rise = -kFastestFall;
		return;
	}
	if (length(stick) == 0.0f) return;
	// Speed from before the jump is kept, even if it is over the limit.
	const float fastest = std::max(super_jump_speed(), length(jump.travel));
	jump.travel = jump.travel + stick * (kAcceleration * seconds);
	if (length(jump.travel) > fastest) jump.travel = unit(jump.travel) * fastest;
	turn_towards(player, stick, seconds);
}

// Returns whether the player has landed.
bool fly(Ped player)
{
	const DWORD now = GetTickCount();
	const float seconds = std::clamp(native::GET_FRAME_TIME(), 0.001f, kLongestFrame);
	if (!jump.diving && now - jump.startedAt < kRiseHeldFor)
		steer(player, seconds);
	else
	{
		const Vector3 actual = native::GET_ENTITY_VELOCITY(player);
		const bool touching = native::HAS_ENTITY_COLLIDED_WITH_ANYTHING(player);
		if (touching) // or it would keep pushing into a wall or ceiling
		{
			jump.travel = level(actual);
			jump.rise = std::min(jump.rise, actual.z);
		}
		if (std::fabs(actual.z) > kStill) jump.lastMoved = now;
		if (native::IS_ENTITY_IN_WATER(player) || now - jump.lastMoved > kLandedIfStillFor) return true;
		steer(player, seconds);
		if (jump.rise <= 0.0f)
		{
			const float height = height_above_ground(player, seconds);
			if (height < (touching ? kLandedIfTouching : kLanded)) return true;
			jump.rise = std::max(jump.rise, -height / seconds); // to touch down, not crash through
		}
	}
	set_velocity(player, make_vector(jump.travel.x, jump.travel.y, jump.rise));
	jump.rise = std::max(jump.rise - kGravity * seconds, -kFastestFall);
	stop_skydiving(player);
	hold_jump_pose(player);
	return false;
}

void land(Ped player)
{
	jump = Jump();
	drop_jump_pose(player);
	give_parachute_back();
	if (native::IS_ENTITY_IN_WATER(player)) return;
	set_velocity(player, make_vector(0.0f, 0.0f, 0.0f));
	native::CLEAR_PED_TASKS_IMMEDIATELY(player); // or the game has them stumble or roll
	heldUntil = GetTickCount() + kHeldAfterLanding;
}

void stay_put(Ped player)
{
	block_walking();
	set_velocity(player, make_vector(0.0f, 0.0f, std::min(native::GET_ENTITY_VELOCITY(player).z, 0.0f)));
}

void give_up(Ped player)
{
	if (jump.going) drop_jump_pose(player);
	give_parachute_back();
	jump = Jump();
	heldUntil = 0;
}

void update_jump(Ped player)
{
	static Ped last = 0; // as the player can change character
	if (player != last)
	{
		if (last && native::DOES_ENTITY_EXIST(last)) give_up(last);
		jump = Jump();
		heldUntil = 0;
		last = player;
	}
	// One that is under way is finished even if the switch is turned off.
	if ((!switches::superJump.on && !jump.going) || !on_foot(player) || busy(player)) return give_up(player);
	prepare_jump_pose();
	if (jump_pressed() && switches::superJump.on) start_jump(player);
	if (jump.going)
	{
		if (dive_pressed()) start_dive();
		protect_from_falls(kSafeAfterLanding);
		if (fly(player)) land(player);
	}
	if (GetTickCount() < heldUntil) stay_put(player);
}

} // namespace

void update_super_jump()
{
	update_jump(native::PLAYER_PED_ID());
}

bool super_jumping()
{
	return jump.going;
}
