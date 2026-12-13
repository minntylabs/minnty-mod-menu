// The volume of the game alone, as in Windows' volume mixer. The game's script
// functions can't change the volume in its own settings.
#pragma once

// Turns it up or down by this many percent. Returns at once: the work is done on a
// thread of its own, so it neither holds up the game nor stops when it is paused.
void change_game_volume(int percent);

// The new volume in percent if it has been set since this was last asked, -1 if
// it hasn't, and kVolumeFailed if it couldn't be set.
constexpr int kVolumeFailed = -2;
int newly_set_volume();
