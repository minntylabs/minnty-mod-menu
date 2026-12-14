// The game has anyone who falls while carrying a parachute start skydiving, so it
// is put away during a super jump.
#pragma once

#include "core/natives.h"

constexpr Hash kParachute = 0xFBAB5776;

// Does nothing if they have none.
void put_parachute_away(Ped player);

// To whoever it was taken from, if anyone.
void give_parachute_back();
