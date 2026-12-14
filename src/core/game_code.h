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

// Puts new code where a call at `nearby` can reach it. Null if there is no room.
uint8_t *add_code_near(const uint8_t *nearby, const std::vector<uint8_t> &code);

// What a call instruction (E8) in the game's code calls, and making it call something
// else, which is also safe while the game is running it.
uint8_t *called_by(const uint8_t *call);
bool redirect_call(uint8_t *call, const uint8_t *target);
