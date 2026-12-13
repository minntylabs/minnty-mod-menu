// Standing between the game and a Windows function it calls.
#pragma once

#include <windows.h>

// Makes the game's own calls to a function, given by its DLL and its number there,
// go to `replacement`. Returns the function they went to before, or null if the
// game doesn't use it.
void *replace_game_import(const char *dll, WORD number, void *replacement);
