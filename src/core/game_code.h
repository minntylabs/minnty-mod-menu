// Finding and changing the game's own code, for what no script function does.
#pragma once

#include <cstdint>
#include <vector>

constexpr int kAnyByte = -1;

// The only place in the game's code that matches, or null if there isn't
// exactly one, as may happen after the game is updated.
uint8_t *find_game_code(const std::vector<int> &pattern);

// Changes one byte of code, which is safe even while the game is running it.
bool change_game_code(uint8_t *at, uint8_t value);
