// What a shot hits. The game's own line test misses vehicles that are more than
// some 15 or 20 metres away, probably as it simplifies those to save work. So beyond
// a few metres, the boxes around vehicles and people are tested here as well.
#pragma once

#include "core/line_test.h"

// As first_in_way. Vehicles and people are only looked for if `kinds` has them.
Obstacle first_shot(const Vector3 &from, const Vector3 &to, int kinds, Entity ignored);
