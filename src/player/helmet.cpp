#include "player/helmet.h"

#include "core/natives.h"
#include "core/switches.h"
#include "core/while_on.h"

constexpr int kNeverPutsOnHelmet = 380;

static WhileOn noHelmet;

// Repeated, as the game forgets it on changing character or after dying.
void update_helmet()
{
	noHelmet.update(active(switches::noHelmet), [](bool on) {
		const Ped ped = native::PLAYER_PED_ID();
		native::SET_PED_HELMET(ped, !on);
		native::SET_PED_CONFIG_FLAG(ped, kNeverPutsOnHelmet, on);
		if (on && native::IS_PED_WEARING_HELMET(ped)) native::REMOVE_PED_HELMET(ped, true);
	});
}
