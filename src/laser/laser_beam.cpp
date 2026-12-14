// The beam is made of flat strips along the same line, turned to face the camera.
// Wide faint ones look like a glow. Over them are two whose edges ripple, and the
// core, which is straight.
#include "laser/laser_beam.h"

#include "core/noise.h"
#include "core/vectors.h"
#include "laser/laser_colour.h"

#include <algorithm>
#include <vector>

namespace {

struct Colour
{
	Rgb rgb;
	int alpha;
};

// From the laser's edge colour, at 0, to that of its core, at 1
struct Shade
{
	float towardsCore;
	int alpha;
};

struct Strip
{
	float halfWidth; // metres
	Shade shade;
};

constexpr Strip kGlow[] = {{0.50f, {0.0f, 14}}, {0.34f, {0.1f, 20}}, {0.22f, {0.2f, 30}}};
constexpr Strip kFizz[] = {{0.11f, {0.0f, 85}}, {0.065f, {0.4f, 150}}};
constexpr Strip kCore = {0.035f, {1.0f, 255}};

// The edges are worked out at points along the beam, which get further apart
// with distance, as fewer are needed to look as detailed.
constexpr float kFirstStep = 0.15f, kStepGrowth = 0.05f;
constexpr float kDetailedTo = 100.0f, kFarStepGrowth = 0.8f;

// Further than this from the camera it is drawn wider than it is, or it would soon
// be too thin to see. It still narrows with distance, but slowly.
constexpr float kTrueWidthTo = 25.0f, kWidening = 0.7f;

// It leaves the headlight narrow, and is at its full width after this many metres.
constexpr float kWidensOver = 1.5f, kWidthAtLight = 0.2f;

// The ripples, in two sizes, race away from the vehicle.
constexpr float kRipplesPerMetre = 1.3f, kFizzPerMetre = 5.0f;
constexpr float kRipplesPerSecond = 14.0f, kFizzPerSecond = 35.0f;
constexpr float kSpikes = 2.2f; // how far the largest stick out, as a multiple of the width

constexpr int kFlareCorners = 14;
constexpr float kFlareRadius = 0.55f;
constexpr float kFlareTowardsCamera = 0.15f; // metres, clear of the surface it is on

constexpr char kSparkAsset[] = "core", kSparks[] = "ent_dst_elec_fire_sp";
constexpr DWORD kSparksEvery = 80;

Colour coloured(const Shade &shade)
{
	const LaserLook &look = laser_look();
	auto mixed = [&shade](int edge, int core) { return edge + static_cast<int>((core - edge) * shade.towardsCore); };
	return {{mixed(look.edge.red, look.core.red), mixed(look.edge.green, look.core.green), mixed(look.edge.blue, look.core.blue)}, shade.alpha};
}

void draw_triangle(const Vector3 &a, const Vector3 &b, const Vector3 &c, const Colour &colour)
{
	native::DRAW_POLY(a, b, c, colour.rgb.red, colour.rgb.green, colour.rgb.blue, colour.alpha);
}

float magnification(float fromCamera)
{
	return fromCamera > kTrueWidthTo ? std::pow(fromCamera / kTrueWidthTo, kWidening) : 1.0f;
}

// Everything needed to draw on the flat plane that faces the camera
struct Ribbon
{
	Vector3 start, along, right, camera;
	float length;

	Vector3 at(float distance, float sideways) const { return start + along * distance + right * sideways; }

	float magnified(float distance) const { return magnification(length_to_camera(distance)); }
	float length_to_camera(float distance) const { return ::length(start + along * distance - camera); }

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
	for (float at = 0.0f; at < length; at += at < kDetailedTo ? kFirstStep + at * kStepGrowth : at * kFarStepGrowth) points.push_back(at);
	points.push_back(length);
	return points;
}

void draw_fizzing(const Ribbon &ribbon, const Strip &strip, const std::vector<float> &points, float seconds, float seed)
{
	auto left = [&](float at) { return fizzing_edge(strip.halfWidth, at, seconds, seed) * ribbon.magnified(at); };
	auto right = [&](float at) { return fizzing_edge(strip.halfWidth, at, seconds, seed + 1000.0f) * ribbon.magnified(at); };
	const Colour colour = coloured(strip.shade);
	for (std::size_t i = 1; i < points.size(); i++)
		ribbon.draw(points[i - 1], points[i], left(points[i - 1]), right(points[i - 1]), left(points[i]), right(points[i]), colour);
}

void draw_straight(const Ribbon &ribbon, const Strip &strip)
{
	auto half = [&](float at) { return strip.halfWidth * widening(at) * ribbon.magnified(at); };
	const Colour colour = coloured(strip.shade);
	float from = 0.0f;
	for (float next = kWidensOver; from < ribbon.length; next = next < kTrueWidthTo ? kTrueWidthTo : next * (1.0f + kFarStepGrowth))
	{
		const float to = std::min(next, ribbon.length);
		ribbon.draw(from, to, half(from), half(from), half(to), half(to), colour);
		from = to;
	}
}

// A jagged, flickering star that faces the camera
void draw_flare(const Vector3 &where, const Vector3 &camera, float seconds)
{
	constexpr float kFullTurn = 6.2831853f;
	const Vector3 towards = unit(camera - where);
	const float larger = magnification(length(camera - where));
	const Vector3 right = unit(cross(make_vector(0.0f, 0.0f, 1.0f), towards)), up = cross(towards, right);
	const Vector3 centre = where + towards * kFlareTowardsCamera;
	for (const Strip &layer : {Strip{kFlareRadius, {0.0f, 60}}, Strip{kFlareRadius * 0.5f, {0.8f, 190}}})
	{
		auto corner = [&](int i) {
			const float angle = kFullTurn * static_cast<float>(i) / kFlareCorners;
			const float flicker = noise(static_cast<float>(i % kFlareCorners) * 37.0f + seconds * 30.0f);
			const float radius = layer.halfWidth * (0.35f + flicker) * larger;
			return centre + right * (std::cos(angle) * radius) + up * (std::sin(angle) * radius);
		};
		const Colour colour = coloured(layer.shade);
		for (int i = 0; i < kFlareCorners; i++) draw_triangle(centre, corner(i), corner(i + 1), colour);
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
		const Ribbon ribbon = {beam.start, along, unit(right), camera, beamLength};
		const std::vector<float> points = points_along(beamLength);
		const float seed = static_cast<float>(beam.number) * 5000.0f;
		for (const Strip &strip : kGlow) draw_straight(ribbon, strip);
		for (const Strip &strip : kFizz) draw_fizzing(ribbon, strip, points, seconds, seed + strip.halfWidth * 10000.0f);
		draw_straight(ribbon, kCore);
	}

	if (!beam.landed) return;
	draw_flare(beam.end, camera, seconds);
	throw_sparks(beam.number, beam.end);
}
