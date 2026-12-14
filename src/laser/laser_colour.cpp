#include "laser/laser_colour.h"

#include "core/choices.h"

#include <iterator>

namespace {

// In the order of choices::kLaserColours
constexpr LaserLook kLooks[] = {
	{{255, 85, 0}, {255, 140, 10}, {255, 100, 10}},      // orange
	{{255, 0, 0}, {255, 70, 55}, {255, 20, 15}},         // red
	{{255, 190, 0}, {255, 235, 70}, {255, 205, 40}},     // yellow
	{{0, 255, 40}, {120, 255, 120}, {30, 255, 60}},      // green
	{{0, 150, 255}, {135, 220, 255}, {60, 180, 255}},    // sky blue
	{{0, 35, 255}, {70, 110, 255}, {20, 60, 255}},       // blue
	{{130, 0, 255}, {185, 95, 255}, {150, 40, 255}},     // purple
	{{255, 20, 150}, {255, 135, 205}, {255, 60, 170}},   // pink
	{{190, 215, 255}, {255, 255, 255}, {235, 242, 255}}, // white
};
static_assert(std::size(kLooks) == std::size(choices::kLaserColours));

} // namespace

const LaserLook &laser_look()
{
	return kLooks[choices::laserColour.chosen];
}
