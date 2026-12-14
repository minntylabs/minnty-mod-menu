#include "vehicle/bike_view.h"

#include "core/levels.h"
#include "core/switches.h"
#include "menu/message.h"
#include "vehicle/bike_cameras.h"

#include <windows.h>

namespace {

// The views may not be in memory yet just after the game starts. Now and then only
// some of them are found at first, so it looks once more, everywhere, later.
constexpr int kMostTries = 5;
constexpr DWORD kTryAgainAfter = 2000, kLookForMoreAfter = 30000;
constexpr int kUnknown = -1;

enum class Stage { LookingForFirst, LookingForMore, Finished };

BikeCameras cameras;
Stage stage = Stage::LookingForFirst;
int tries = 0;
DWORD nextSearch = 0;
int raisedBy = 0;

void finish_search()
{
	raisedBy = kUnknown; // newly found ones aren't raised yet
	if (stage == Stage::LookingForMore)
		stage = Stage::Finished;
	else if (cameras.found_any())
	{
		stage = Stage::LookingForMore;
		nextSearch = GetTickCount() + kLookForMoreAfter;
	}
	else if (++tries < kMostTries)
		nextSearch = GetTickCount() + kTryAgainAfter;
	else
	{
		stage = Stage::Finished;
		show_message("can't raise the bike view in this game version");
	}
}

void update_search(bool needed)
{
	if (cameras.searching())
	{
		cameras.search_further();
		if (!cameras.searching()) finish_search();
	}
	else if (needed && stage != Stage::Finished && GetTickCount() >= nextSearch)
		cameras.start_search(stage == Stage::LookingForMore);
}

} // namespace

void update_bike_view()
{
	const int wanted = switches::allCheats.on ? levels::bikeView.amount : 0;
	update_search(wanted != 0);
	if (!cameras.found_any() || wanted == raisedBy) return;
	cameras.raise_by(static_cast<float>(wanted));
	raisedBy = wanted;
}
