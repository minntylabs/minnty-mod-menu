#!/bin/sh
# Builds MinntyModMenu.asi (a 64-bit Windows DLL) with MinGW.
set -e
cd "$(dirname "$0")"
x86_64-w64-mingw32-g++ -O2 -std=c++17 -Wall -Wextra -Wno-cast-function-type -Isrc \
    -shared -static -s -o MinntyModMenu.asi $(find src -name '*.cpp' | sort) -lole32 -luuid -lwinmm
