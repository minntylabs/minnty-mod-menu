#include "laser/laser_light.h"

#include "core/noise.h"
#include "core/vectors.h"
#include "laser/laser_colour.h"

#include <algorithm>

namespace {

struct Light
{
	float range, brightness; // range in metres
};

constexpr Light kAlongBeam = {14.0f, 10.0f}, kLanding = {12.0f, 10.0f}, kSource = {6.0f, 6.0f};

// One row for all the beams, above them so as to spread over more of the road
constexpr float kAlongAt[] = {4.0f, 10.0f, 17.0f, 26.0f, 38.0f, 54.0f, 75.0f, 100.0f}; // metres
constexpr float kAbove = 0.6f;

constexpr float kBackFromLanding = 0.4f;
constexpr float kFlickersPerSecond = 25.0f;

void shine(const Vector3 &where, const Light &light, float flicker)
{
	const Rgb colour = laser_look().light;
	native::DRAW_LIGHT_WITH_RANGE(where.x, where.y, where.z, colour.red, colour.green, colour.blue, light.range, light.brightness * flicker);
}

float present_flicker()
{
	return 0.75f + 0.5f * noise(clock_seconds() * kFlickersPerSecond);
}

} // namespace

void light_laser_source(const Vector3 &where)
{
	shine(where, kSource, present_flicker());
}

void cast_laser_light(const std::vector<LaserBeam> &beams)
{
	const float flicker = present_flicker();
	const LaserBeam &first = beams.front(), &last = beams.back();
	const Vector3 start = (first.start + last.start) * 0.5f, end = (first.end + last.end) * 0.5f;
	const float reach = std::min(length(first.end - first.start), length(last.end - last.start));
	const Vector3 along = unit(end - start);
	for (float at : kAlongAt)
		if (at < reach) shine(start + along * at + make_vector(0.0f, 0.0f, kAbove), kAlongBeam, flicker);

	for (const LaserBeam &beam : beams)
		if (beam.landed) shine(beam.end - unit(beam.end - beam.start) * kBackFromLanding, kLanding, flicker);
}
