#!/bin/sh
# Builds the menu and tests it without the game, against a stand-in for Script
# Hook V. Needs Wine: set WINE to its path if it isn't installed as `wine`.
set -e
cd "$(dirname "$0")/.."
./build.sh
mkdir -p tests/build
cp MinntyModMenu.asi MinntyModMenu.ini tests/build/
cd tests/build
rm -f MinntyModMenu.log
printf '[Levels]\r\nLaserVolume=0\r\n' > MinntyModMenuSwitches.ini # quietly
compile="x86_64-w64-mingw32-g++ -std=c++17 -O1 -Wall -Wextra -Wno-cast-function-type -static"
$compile -I../../src -shared -o ScriptHookV.dll ../../src/laser/laser_synth.cpp ../fake_game.cpp ../tests.cpp ../controller_tests.cpp ../repair_tests.cpp ../script_hook.def -lole32 -luuid
$compile -shared -o xinput1_4.dll ../fake_xinput.cpp ../xinput.def
x86_64-w64-mingw32-dlltool -d ../game_xinput.def -l libgame_xinput.a
$compile -o tests.exe ../loader.cpp libgame_xinput.a
export WINEDLLOVERRIDES="xinput1_4=n"
export WINEDEBUG="${WINEDEBUG:--all}" WINEPREFIX="${WINEPREFIX:-$PWD/wine}"
"${WINE:-wine}" tests.exe
"${WINE:-wine}" tests.exe again
