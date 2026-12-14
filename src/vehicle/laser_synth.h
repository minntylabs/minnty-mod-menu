// Makes the laser's sound, one sample at a time: a deep buzz with a fizz over it,
// which starts with a falling zap and sinks away when the laser stops.
#pragma once

#include <cstdint>

class LaserSynth
{
public:
	static constexpr int kSampleRate = 48000;

	// The next sample, from -1 to 1. `firing` is whether the laser is on.
	float next(bool firing);

	// Whether it has faded away completely.
	bool silent() const { return loudness <= 0.0f; }

private:
	float random(); // from -1 to 1

	float loudness = 0.0f; // from 0 to 1
	float sinceStart = 0.0f; // seconds
	float phases[3] = {}, zapPhase = 0.0f, flutterPhase = 0.0f;
	float buzzSmoothed = 0.0f, noiseLow = 0.0f, noiseBand = 0.0f;
	float crackle = 0.0f;
	std::uint32_t seed = 0x1234567u;
};
