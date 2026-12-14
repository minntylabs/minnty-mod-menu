#include "player/super_jump.h"

#include "core/camera.h"
#include "core/settings.h"
#include "core/switches.h"
#include "core/vectors.h"
#include "core/while_on.h"

#include <algorithm>
#include <initializer_list>

namespace {

constexpr int kPlayerControls = 0;
constexpr int kJump = 22;                          // X, or the space bar
constexpr int kMoveSideways = 30, kMoveAhead = 31; // the left stick, or A and D, and W and S

constexpr float kGravity = 9.8f;       // metres a second, each second
constexpr float kAcceleration = 30.0f; // the same, with the stick fully over
constexpr float kLeastStick = 0.15f;
constexpr float kTurnRate = 540.0f;    // degrees a second, to face the way the stick points
constexpr float kLongestFrame = 0.1f;  // seconds
constexpr float kDegreesPerRadian = 180.0f / 3.14159265f;

constexpr DWORD kTakeOffWithin = 1000;    // ms: the game crouches before it jumps
constexpr DWORD kAirborneAfterJump = 500; // feet may still count as touching the ground
constexpr DWORD kRiseHeldFor = 150;       // as the game's own jump sets a speed too
constexpr DWORD kSafeAfterLanding = 500;

struct Jump
{
	bool going = false;
	Vector3 travel = {}; // level with the ground, in metres a second
	float riseSpeed = 0.0f;
	DWORD startedAt = 0;
} jump;

DWORD takeOffUntil = 0; // while the button has been pressed, but the feet haven't left the ground

// Without this the game makes anyone who falls far go limp, and then die.
struct Protection
{
	Ped person = 0;
	DWORD until = 0;
	WhileOn applied;

	void update(Ped player)
	{
		if (!person) person = player;
		const bool on = person == player && GetTickCount() < until;
		applied.update(on, [this](bool apply) {
			if (!native::DOES_ENTITY_EXIST(person)) return;
			native::SET_PED_CAN_RAGDOLL(person, !apply);
			native::SET_ENTITY_PROOFS(person, false, false, false, apply, false, false, false, false);
		});
		if (!on) person = 0;
	}
} protection;

bool able_to_jump(Ped player)
{
	return switches::superJump.on && native::IS_PLAYER_CONTROL_ON(native::PLAYER_ID()) &&
		!native::IS_ENTITY_DEAD(player) && !native::IS_PED_IN_ANY_VEHICLE(player, true);
}

bool climbing(Ped player)
{
	return native::IS_PED_CLIMBING(player) || native::IS_PED_VAULTING(player);
}

bool parachute_open(Ped player)
{
	constexpr int kOpening = 1, kOpen = 2;
	const int state = native::GET_PED_PARACHUTE_STATE(player);
	return state == kOpening || state == kOpen;
}

bool in_air(Ped player)
{
	return (jump.going && GetTickCount() - jump.startedAt < kAirborneAfterJump) || native::IS_ENTITY_IN_AIR(player);
}

// It is taken away from the game in the air, but needed on the ground to take off.
bool jump_pressed()
{
	if (jump.going) native::DISABLE_CONTROL_ACTION(kPlayerControls, kJump, true);
	return native::IS_CONTROL_JUST_PRESSED(kPlayerControls, kJump) || native::IS_DISABLED_CONTROL_JUST_PRESSED(kPlayerControls, kJump);
}

// Where the left stick points, as seen by the camera. Its length is at most 1.
Vector3 stick_direction()
{
	for (int control : {kMoveSideways, kMoveAhead}) native::DISABLE_CONTROL_ACTION(kPlayerControls, control, true);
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
	if (!jump.going) jump.travel = level(native::GET_ENTITY_VELOCITY(player));
	jump.going = true;
	jump.riseSpeed = std::sqrt(2.0f * kGravity * super_jump_height());
	jump.startedAt = GetTickCount();
	takeOffUntil = 0;
}

void fly(Ped player)
{
	const DWORD sinceStart = GetTickCount() - jump.startedAt;
	const float seconds = std::min(native::GET_FRAME_TIME(), kLongestFrame);
	Vector3 velocity = native::GET_ENTITY_VELOCITY(player);
	if (sinceStart < kRiseHeldFor)
		velocity.z = jump.riseSpeed - kGravity * static_cast<float>(sinceStart) / 1000.0f;
	else if (native::HAS_ENTITY_COLLIDED_WITH_ANYTHING(player))
		jump.travel = level(velocity); // or it would keep pushing into a wall

	const Vector3 stick = stick_direction();
	if (length(stick) > 0.0f)
	{
		// Speed from before the jump is kept, even if it is over the limit.
		const float fastest = std::max(super_jump_speed(), length(jump.travel));
		jump.travel = jump.travel + stick * (kAcceleration * seconds);
		if (length(jump.travel) > fastest) jump.travel = unit(jump.travel) * fastest;
		turn_towards(player, stick, seconds);
	}
	set_velocity(player, make_vector(jump.travel.x, jump.travel.y, velocity.z));
}

void update_jump(Ped player)
{
	static Ped last = 0; // as the player can change character
	if (player != last || !able_to_jump(player))
	{
		last = player;
		jump = Jump();
		takeOffUntil = 0;
		return;
	}
	native::SET_SUPER_JUMP_THIS_FRAME(native::PLAYER_ID());

	const DWORD now = GetTickCount();
	if (jump.going && (!in_air(player) || climbing(player) || parachute_open(player))) jump = Jump();
	if (jump_pressed()) takeOffUntil = now + kTakeOffWithin;
	if (climbing(player) || parachute_open(player)) takeOffUntil = 0;
	if (now < takeOffUntil && in_air(player)) start_jump(player);
	if (!jump.going) return;
	fly(player);
	protection.until = now + kSafeAfterLanding;
}

} // namespace

void update_super_jump()
{
	const Ped player = native::PLAYER_PED_ID();
	update_jump(player);
	protection.update(player);
}
