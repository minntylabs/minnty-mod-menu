// Where the menu's own files are.
#pragma once

#include <string>

#include <windows.h>

// Call first, when the .asi is loaded.
void remember_module(HMODULE module);

// The .asi's own path with `ending` in place of ".asi".
std::string file_beside_module(const char *ending);
