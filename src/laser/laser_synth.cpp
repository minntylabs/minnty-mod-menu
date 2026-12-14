#include "laser/laser_synth.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kStep = 1.0f / LaserSynth::kSampleRate; // seconds
constexpr float kFullTurn = 6.2831853f;

constexpr float kFadeIn = 0.015f, kFadeOut = 0.18f; // seconds

// Notes a little out of tune with each other, so that they throb
constexpr float kNotes[] = {82.0f, 82.9f, 164.6f}; // hertz
constexpr float kSinksTo = 0.5f; // the pitch at the end of fading out

constexpr float kFlutter = 17.0f; // hertz

constexpr float kBuzzSmoothing = 0.22f; // less is duller
constexpr float kFizzPitch = 4200.0f;   // hertz
constexpr float kCracklesPerSecond = 45.0f, kCrackleLasts = 0.012f;

constexpr float kBuzzLevel = 0.75f, kFizzLevel = 0.22f, kCrackleLevel = 0.6f;
constexpr float kOverallLevel = 0.5f;

float advance(float &phase, float hertz)
{
	phase += hertz * kStep;
	phase -= std::floor(phase);
	return phase;
}

} // namespace

float LaserSynth::random()
{
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return static_cast<float>(seed >> 8) / 8388608.0f - 1.0f;
}

float LaserSynth::next(bool firing)
{
	loudness = std::clamp(loudness + (firing ? kStep / kFadeIn : -kStep / kFadeOut), 0.0f, 1.0f);
	if (silent()) return 0.0f;

	const float pitch = firing ? 1.0f : kSinksTo + (1.0f - kSinksTo) * loudness;
	float buzz = 0.0f;
	for (int i = 0; i < 3; i++) buzz += (2.0f * advance(phases[i], kNotes[i] * pitch) - 1.0f) / 3.0f;
	buzzSmoothed += (buzz - buzzSmoothed) * kBuzzSmoothing;
	const float flutter = 0.85f + 0.15f * std::sin(kFullTurn * advance(flutterPhase, kFlutter));

	// Noise with only the part around one pitch let through
	const float tuning = 2.0f * std::sin(kFullTurn * 0.5f * kFizzPitch * kStep);
	noiseLow += tuning * noiseBand;
	noiseBand += tuning * (random() - noiseLow - noiseBand);
	if ((random() + 1.0f) / 2.0f < kCracklesPerSecond * kStep) crackle = 1.0f;
	crackle *= 1.0f - kStep / kCrackleLasts;
	const float fizz = noiseBand * (kFizzLevel + kCrackleLevel * crackle);

	const float mixed = buzzSmoothed * flutter * kBuzzLevel + fizz;
	return std::tanh(mixed * 1.8f) * kOverallLevel * loudness * loudness;
}
