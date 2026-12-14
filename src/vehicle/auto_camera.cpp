#include "vehicle/auto_camera.h"

#include "core/switches.h"
#include "core/natives.h"

namespace {

// The game remembers a view for each of these situations: on foot, then car,
// motorbike, boat, aircraft, submarine and helicopter.
constexpr int kOnFoot = 0, kFirstVehicle = 1, kLastVehicle = 6;
constexpr int kClosestThirdPerson = 0, kFirstPerson = 4;

// Repeated for a moment, as the game is still changing over itself. After that
// the player can choose another view.
constexpr DWORD kRepeatFor = 300;

enum class Place { Unknown, OnFoot, InVehicle };

Place place = Place::Unknown;
DWORD repeatUntil = 0;

void set_view(int situation, int view)
{
	native::SET_CAM_VIEW_MODE_FOR_CONTEXT(situation, view);
}

} // namespace

void update_auto_camera()
{
	if (!active(switches::autoCamera))
	{
		place = Place::Unknown;
		return;
	}
	Place now = native::IS_PED_IN_ANY_VEHICLE(native::PLAYER_PED_ID(), false) ? Place::InVehicle : Place::OnFoot;
	if (now != place)
	{
		place = now;
		repeatUntil = GetTickCount() + kRepeatFor;
	}
	if (GetTickCount() >= repeatUntil) return;
	if (place == Place::OnFoot)
		set_view(kOnFoot, kClosestThirdPerson);
	else
		for (int situation = kFirstVehicle; situation <= kLastVehicle; situation++)
			set_view(situation, kFirstPerson);
}
