#include "laser/laser_light.h"

#include "core/noise.h"
#include "core/vectors.h"

#include <algorithm>

namespace {

struct Light
{
	float range, brightness; // range in metres
};

constexpr Light kAlongBeam = {14.0f, 10.0f}, kLanding = {12.0f, 10.0f}, kOwnVehicle = {6.0f, 6.0f};

// One row for both beams, above them so as to spread over more of the road
constexpr float kAlongAt[] = {4.0f, 10.0f, 17.0f, 26.0f, 38.0f, 54.0f, 75.0f, 100.0f}; // metres
constexpr float kAbove = 0.6f;

constexpr float kBackFromLanding = 0.4f;
constexpr float kAheadOfVehicle = 0.9f, kAboveVehicle = 0.5f; // so that it falls on the bonnet
constexpr float kFlickersPerSecond = 25.0f;

void shine(const Vector3 &where, const Light &light, float flicker)
{
	native::DRAW_LIGHT_WITH_RANGE(where.x, where.y, where.z, 255, 100, 10, light.range, light.brightness * flicker);
}

void light_own_vehicle(Vehicle vehicle, float flicker)
{
	Vector3 low = {}, high = {};
	native::GET_MODEL_DIMENSIONS(native::GET_ENTITY_MODEL(vehicle), &low, &high);
	for (float height : {(low.z + high.z) / 2.0f, high.z + kAboveVehicle})
		shine(native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(vehicle, 0.0f, high.y + kAheadOfVehicle, height), kOwnVehicle, flicker);
}

} // namespace

void cast_laser_light(Vehicle vehicle, const std::vector<LaserBeam> &beams)
{
	const float flicker = 0.75f + 0.5f * noise(clock_seconds() * kFlickersPerSecond);
	light_own_vehicle(vehicle, flicker);

	const LaserBeam &first = beams.front(), &last = beams.back();
	const Vector3 start = (first.start + last.start) * 0.5f, end = (first.end + last.end) * 0.5f;
	const float reach = std::min(length(first.end - first.start), length(last.end - last.start));
	const Vector3 along = unit(end - start);
	for (float at : kAlongAt)
		if (at < reach) shine(start + along * at + make_vector(0.0f, 0.0f, kAbove), kAlongBeam, flicker);

	for (const LaserBeam &beam : beams)
		if (beam.landed) shine(beam.end - unit(beam.end - beam.start) * kBackFromLanding, kLanding, flicker);
}
