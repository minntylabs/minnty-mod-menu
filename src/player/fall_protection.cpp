#include "player/fall_protection.h"

#include "core/natives.h"
#include "core/while_on.h"

#include <algorithm>

namespace {

Ped person = 0; // as the player can change character
DWORD until = 0;
WhileOn applied;

} // namespace

void protect_from_falls(DWORD duration)
{
	until = std::max(until, GetTickCount() + duration);
}

// Without this the game makes anyone who falls far go limp, and then die.
void update_fall_protection()
{
	const Ped player = native::PLAYER_PED_ID();
	if (!person) person = player;
	const bool on = person == player && GetTickCount() < until;
	applied.update(on, [](bool apply) {
		if (!native::DOES_ENTITY_EXIST(person)) return;
		native::SET_PED_CAN_RAGDOLL(person, !apply);
		native::DISABLE_PED_PAIN_AUDIO(person, apply); // screams too
		native::SET_ENTITY_PROOFS(person, false, false, false, apply, false, false, false, false);
	});
	if (!on) person = 0;
}
