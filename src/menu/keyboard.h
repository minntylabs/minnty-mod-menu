// The keys that work the menu. A separate controller program can press
// these too, and cannot see the menu: so F4 only ever opens it, and F9 only ever
// closes it.
#pragma once

#include <windows.h>

enum class Key { Open, Close, Up, Down, Left, Right, Select, Back, Count };

// Script Hook V calls this, on a different thread from everything else.
void on_key(DWORD code, WORD repeats, BYTE scanCode, BOOL extended, BOOL withAlt, BOOL wasDown, BOOL isUp);

// Whether the key has been pressed since this was last asked.
bool pressed(Key key);

// The same, and again at intervals while it is held.
bool pressed_or_repeating(Key key);

// Forgets any presses not yet asked about.
void forget_presses();
