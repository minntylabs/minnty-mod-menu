// The beam is made of flat strips along the same line, turned to face the camera.
// Wide faint ones look like a glow. Over them are two whose edges ripple, and the
// core, which is straight.
#include "vehicle/laser_beam.h"

#include "core/vectors.h"

#include <algorithm>
#include <vector>

namespace {

struct Colour
{
	int red, green, blue, alpha;
};

struct Strip
{
	float halfWidth; // metres
	Colour colour;
};

constexpr Strip kGlow[] = {{0.50f, {255, 90, 0, 14}}, {0.34f, {255, 95, 0, 20}}, {0.22f, {255, 100, 0, 30}}};
constexpr Strip kFizz[] = {{0.11f, {255, 85, 0, 85}}, {0.065f, {255, 110, 0, 150}}};
constexpr Strip kCore = {0.035f, {255, 140, 10, 255}};

// The edges are worked out at points along the beam, which get further apart
// with distance, as fewer are needed to look as detailed.
constexpr float kFirstStep = 0.15f, kStepGrowth = 0.05f;

// It leaves the headlight narrow, and is at its full width after this many metres.
constexpr float kWidensOver = 1.5f, kWidthAtLight = 0.2f;

// The ripples, in two sizes, race away from the vehicle.
constexpr float kRipplesPerMetre = 1.3f, kFizzPerMetre = 5.0f;
constexpr float kRipplesPerSecond = 14.0f, kFizzPerSecond = 35.0f;
constexpr float kSpikes = 2.2f; // how far the largest stick out, as a multiple of the width

constexpr Colour kLight = {255, 100, 10, 0};
constexpr float kLightAt[] = {2.0f, 8.0f, 18.0f, 35.0f, 60.0f}; // metres along the beam
constexpr float kLightRange = 9.0f, kLightBrightness = 3.0f;
constexpr float kLandingRange = 12.0f, kLandingBrightness = 9.0f;

constexpr int kFlareCorners = 14;
constexpr float kFlareRadius = 0.55f;
constexpr float kFlareTowardsCamera = 0.15f; // metres, clear of the surface it is on

constexpr char kSparkAsset[] = "core", kSparks[] = "ent_dst_elec_fire_sp";
constexpr DWORD kSparksEvery = 80;

// From 0 to 1, and always the same for the same whole number
float scrambled(int number)
{
	std::uint32_t n = static_cast<std::uint32_t>(number) * 0x9E3779B1u;
	n = (n ^ (n >> 15)) * 0x85EBCA77u;
	n = (n ^ (n >> 13)) * 0xC2B2AE3Du;
	return static_cast<float>((n ^ (n >> 16)) & 0xFFFF) / 65535.0f;
}

// Random, from 0 to 1, but changing smoothly with `at`
float noise(float at)
{
	const float whole = std::floor(at);
	const float part = at - whole;
	const int number = static_cast<int>(whole);
	const float blend = part * part * (3.0f - 2.0f * part);
	return scrambled(number) * (1.0f - blend) + scrambled(number + 1) * blend;
}

// In seconds. Starts again every few minutes, to stay precise.
float clock_seconds()
{
	return static_cast<float>(GetTickCount() % 300000) / 1000.0f;
}

Vector3 unit(const Vector3 &vector)
{
	return vector * (1.0f / std::max(length(vector), 0.0001f));
}

void draw_triangle(const Vector3 &a, const Vector3 &b, const Vector3 &c, const Colour &colour)
{
	native::DRAW_POLY(a, b, c, colour.red, colour.green, colour.blue, colour.alpha);
}

// Everything needed to draw on the flat plane that faces the camera
struct Ribbon
{
	Vector3 start, along, right;
	float length;

	Vector3 at(float distance, float sideways) const { return start + along * distance + right * sideways; }

	void draw(float from, float to, float left1, float right1, float left2, float right2, const Colour &colour) const
	{
		const Vector3 a = at(from, -left1), b = at(from, right1), c = at(to, right2), d = at(to, -left2);
		draw_triangle(a, b, c, colour);
		draw_triangle(a, c, d, colour);
	}
};

// As a fraction of the full width
float widening(float distance)
{
	return std::min(kWidthAtLight + (1.0f - kWidthAtLight) * distance / kWidensOver, 1.0f);
}

// How far one edge is from the middle
float fizzing_edge(float halfWidth, float distance, float seconds, float seed)
{
	const float ripple = noise(seed + distance * kRipplesPerMetre - seconds * kRipplesPerSecond);
	const float fizz = noise(seed + 500.0f + distance * kFizzPerMetre - seconds * kFizzPerSecond);
	const float spike = fizz * fizz * fizz * kSpikes;
	return halfWidth * widening(distance) * (0.55f + 0.6f * ripple + spike);
}

std::vector<float> points_along(float length)
{
	std::vector<float> points;
	for (float at = 0.0f; at < length; at += kFirstStep + at * kStepGrowth) points.push_back(at);
	points.push_back(length);
	return points;
}

void draw_fizzing(const Ribbon &ribbon, const Strip &strip, const std::vector<float> &points, float seconds, float seed)
{
	auto left = [&](float at) { return fizzing_edge(strip.halfWidth, at, seconds, seed); };
	auto right = [&](float at) { return fizzing_edge(strip.halfWidth, at, seconds, seed + 1000.0f); };
	for (std::size_t i = 1; i < points.size(); i++)
		ribbon.draw(points[i - 1], points[i], left(points[i - 1]), right(points[i - 1]), left(points[i]), right(points[i]), strip.colour);
}

void draw_straight(const Ribbon &ribbon, const Strip &strip)
{
	const float wideFrom = std::min(kWidensOver, ribbon.length);
	const float narrow = strip.halfWidth * widening(0.0f), wide = strip.halfWidth * widening(wideFrom);
	ribbon.draw(0.0f, wideFrom, narrow, narrow, wide, wide, strip.colour);
	if (wideFrom < ribbon.length) ribbon.draw(wideFrom, ribbon.length, wide, wide, wide, wide, strip.colour);
}

void light_up(const Vector3 &where, float range, float brightness)
{
	native::DRAW_LIGHT_WITH_RANGE(where.x, where.y, where.z, kLight.red, kLight.green, kLight.blue, range, brightness);
}

// A jagged, flickering star that faces the camera
void draw_flare(const Vector3 &where, const Vector3 &camera, float seconds)
{
	constexpr float kFullTurn = 6.2831853f;
	const Vector3 towards = unit(camera - where);
	const Vector3 right = unit(cross(make_vector(0.0f, 0.0f, 1.0f), towards)), up = cross(towards, right);
	const Vector3 centre = where + towards * kFlareTowardsCamera;
	for (const Strip &layer : {Strip{kFlareRadius, {255, 90, 0, 60}}, Strip{kFlareRadius * 0.5f, {255, 130, 10, 190}}})
	{
		auto corner = [&](int i) {
			const float angle = kFullTurn * static_cast<float>(i) / kFlareCorners;
			const float flicker = noise(static_cast<float>(i % kFlareCorners) * 37.0f + seconds * 30.0f);
			const float radius = layer.halfWidth * (0.35f + flicker);
			return centre + right * (std::cos(angle) * radius) + up * (std::sin(angle) * radius);
		};
		for (int i = 0; i < kFlareCorners; i++) draw_triangle(centre, corner(i), corner(i + 1), layer.colour);
	}
}

void throw_sparks(int beam, const Vector3 &where)
{
	static DWORD next[2] = {};
	const DWORD now = GetTickCount();
	if (now < next[beam]) return;
	if (!native::HAS_NAMED_PTFX_ASSET_LOADED(kSparkAsset))
	{
		native::REQUEST_NAMED_PTFX_ASSET(kSparkAsset);
		return;
	}
	next[beam] = now + kSparksEvery;
	native::USE_PARTICLE_FX_ASSET(kSparkAsset);
	native::START_PARTICLE_FX_NON_LOOPED_AT_COORD(kSparks, where.x, where.y, where.z, 1.0f);
}

} // namespace

void draw_laser_beam(const LaserBeam &beam)
{
	const float beamLength = length(beam.end - beam.start);
	if (beamLength < 0.05f) return;
	const Vector3 along = (beam.end - beam.start) * (1.0f / beamLength);
	const Vector3 camera = native::GET_FINAL_RENDERED_CAM_COORD();
	const Vector3 right = cross(along, camera - beam.start);
	const float seconds = clock_seconds();

	if (length(right) > 0.001f) // or the camera is looking straight down it
	{
		const Ribbon ribbon = {beam.start, along, unit(right), beamLength};
		const std::vector<float> points = points_along(beamLength);
		const float seed = static_cast<float>(beam.number) * 5000.0f;
		for (const Strip &strip : kGlow) draw_straight(ribbon, strip);
		for (const Strip &strip : kFizz) draw_fizzing(ribbon, strip, points, seconds, seed + strip.halfWidth * 10000.0f);
		draw_straight(ribbon, kCore);
	}

	const float flicker = 0.75f + 0.5f * noise(seconds * 25.0f);
	for (float at : kLightAt)
		if (at < beamLength) light_up(beam.start + along * at, kLightRange, kLightBrightness * flicker);
	if (!beam.landed) return;
	light_up(beam.end - along * 0.4f, kLandingRange, kLandingBrightness * flicker);
	draw_flare(beam.end, camera, seconds);
	throw_sparks(beam.number, beam.end);
}
