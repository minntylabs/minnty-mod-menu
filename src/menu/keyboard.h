// The keys that work the menu, whether on the keyboard or standing for one of the
// controller's buttons. A separate controller program can press the keyboard's too,
// without seeing the menu: so F4 only ever opens it, F9 only ever closes it, and
// Backspace doesn't close it. The controller's B, as BackOrClose, does.
#pragma once

#include <windows.h>

enum class Key { Open, Close, Up, Down, Left, Right, Select, Preview, Back, BackOrClose, Count };

// Script Hook V calls this, on a different thread from everything else.
void on_key(DWORD code, WORD repeats, BYTE scanCode, BOOL extended, BOOL withAlt, BOOL wasDown, BOOL isUp);

// Presses a key or lets it go. Can be called from any thread.
void set_key(Key key, bool down);

// Whether the key has been pressed since this was last asked.
bool pressed(Key key);

// The same, and again at intervals while it is held.
bool pressed_or_repeating(Key key);

// Forgets any presses not yet asked about.
void forget_presses();
