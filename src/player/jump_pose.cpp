#include "player/jump_pose.h"

namespace {

constexpr char kAnimations[] = "move_jump", kLeap[] = "jump_launch_l";
constexpr DWORD kRetryAfter = 500; // ms, if the game has put something else in its place

DWORD nextTry = 0;

} // namespace

void prepare_jump_pose()
{
	if (!native::HAS_ANIM_DICT_LOADED(kAnimations)) native::REQUEST_ANIM_DICT(kAnimations);
}

void hold_jump_pose(Ped player)
{
	const DWORD now = GetTickCount();
	if (now < nextTry || !native::HAS_ANIM_DICT_LOADED(kAnimations) || native::IS_ENTITY_PLAYING_ANIM(player, kAnimations, kLeap)) return;
	constexpr int kStayOnLastFrame = 2;
	native::TASK_PLAY_ANIM(player, kAnimations, kLeap, kStayOnLastFrame);
	nextTry = now + kRetryAfter;
}

void drop_jump_pose(Ped player)
{
	nextTry = 0;
	native::STOP_ANIM_TASK(player, kAnimations, kLeap);
}
