#include "player/super_run.h"

#include "core/natives.h"
#include "core/settings.h"
#include "core/switches.h"
#include "core/while_on.h"
#include "player/fall_protection.h"
#include "player/super_jump.h"

namespace {

constexpr float kFastestLegs = 1.49f; // the most that the game allows for this one
constexpr DWORD kSafeAfter = 500;     // ms, after the last moment of running or falling

WhileOn fasterLegs;
DWORD safeUntil = 0;

bool sprinting(Ped player)
{
	return switches::superRun.on && !super_jumping() && native::IS_PED_SPRINTING(player) && !native::IS_PED_IN_ANY_VEHICLE(player, true);
}

} // namespace

void update_super_run()
{
	const Ped player = native::PLAYER_PED_ID();
	const bool running = sprinting(player);
	fasterLegs.update(running, [](bool on) {
		native::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(native::PLAYER_ID(), on ? kFastestLegs : 1.0f);
	});
	if (running)
	{
		// Only while sprinting, as it speeds up every other movement too
		native::SET_PED_MOVE_RATE_OVERRIDE(player, super_run_speed());
		native::RESET_PLAYER_STAMINA(native::PLAYER_ID());
	}
	const DWORD now = GetTickCount();
	const bool ranOffEdge = now < safeUntil && native::IS_ENTITY_IN_AIR(player); // and hasn't landed yet
	if (!running && !ranOffEdge) return;
	safeUntil = now + kSafeAfter;
	protect_from_falls(kSafeAfter);
}
