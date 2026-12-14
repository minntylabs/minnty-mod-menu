// The game's trees can't burn by themselves, so flames are placed on them. They
// leave no mark once out.
#include "laser/laser_fires.h"

#include "core/vectors.h"

#include <algorithm>
#include <deque>

namespace {

// The game can only show so many fires at once, so the oldest make way.
constexpr std::size_t kMostFires = 16;
constexpr DWORD kBurnsFor = 15000, kStartEvery = 100; // ms
constexpr float kApart = 1.0f;      // metres
constexpr float kOffSurface = 0.1f; // metres
constexpr int kSpreadsTo = 5;       // further flames that each can start

// The game's materials, from ScriptHookVDotNet: see THIRD_PARTY_NOTICES.md
constexpr Hash kBurns[] = {
	0x8DD4EBB9, 0x22AD7B72, 0x55E5AAEE, 0x8653C6CD, 0xC98F5B61, // bark, bushes (2), leaves, twigs
	0xE47A3E41, 0x4F747B87, 0x92B69883, 0xED932E53,             // long grass, grass, hay, woodchips
	0xE82A6F1C, 0x2114B37D, 0x309F8BB7, 0x0789C7AB,             // solid wood
	0xD35443DE, 0x76D9AC2F, 0xEA3746BD, 0xC8D738E7,             // wooden floors, hollow wood
	0x461D0E9B, 0x2B13503D, 0x981E5200, 0x77E08A22, 0x8070DCF9, // other wood
	0x0E18DFF5, 0xAC038918,                                     // cardboard
};

struct Fire
{
	int id;
	Vector3 where;
	DWORD endsAt;
};

std::deque<Fire> fires; // oldest first
DWORD nextStart = 0;

void put_out_oldest()
{
	native::REMOVE_SCRIPT_FIRE(fires.front().id);
	fires.pop_front();
}

} // namespace

void set_alight(const Obstacle &obstacle)
{
	const DWORD now = GetTickCount();
	if (now < nextStart || std::find(std::begin(kBurns), std::end(kBurns), obstacle.material) == std::end(kBurns)) return;
	const Vector3 where = obstacle.where + obstacle.facing * kOffSurface;
	for (const Fire &fire : fires)
		if (length(fire.where - where) < kApart) return;
	if (fires.size() >= kMostFires) put_out_oldest();
	fires.push_back({native::START_SCRIPT_FIRE(where.x, where.y, where.z, kSpreadsTo, false), where, now + kBurnsFor});
	nextStart = now + kStartEvery;
}

void update_laser_fires()
{
	while (!fires.empty() && GetTickCount() >= fires.front().endsAt) put_out_oldest();
}
