// Smooth randomness, for things that flicker and ripple.
#pragma once

// Random, from 0 to 1, but changing smoothly with `at`. Always the same for the
// same number.
float noise(float at);

// In seconds. Starts again every few minutes, to stay precise.
float clock_seconds();
