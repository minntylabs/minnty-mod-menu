// Words that the game has in its own lists, in the player's language.
#pragma once

#include <string>

// What the game shows for one of its labels, or `otherwise` if it has nothing.
std::string game_text(const char *label, const std::string &otherwise);
