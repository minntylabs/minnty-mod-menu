#!/bin/sh
# Builds the menu and tests it without the game, against a stand-in for Script
# Hook V. Needs Wine: set WINE to its path if it isn't installed as `wine`.
set -e
cd "$(dirname "$0")/.."
./build.sh
mkdir -p tests/build
cp MinntyModMenu.asi MinntyModMenu.ini tests/build/
cd tests/build
rm -f MinntyModMenuSwitches.ini
compile="x86_64-w64-mingw32-g++ -std=c++17 -O1 -Wall -Wextra -Wno-cast-function-type -static"
$compile -shared -o ScriptHookV.dll ../fake_game.cpp ../tests.cpp ../script_hook.def
$compile -o tests.exe ../loader.cpp
export WINEDEBUG="${WINEDEBUG:--all}" WINEPREFIX="${WINEPREFIX:-$PWD/wine}"
"${WINE:-wine}" tests.exe
"${WINE:-wine}" tests.exe again
