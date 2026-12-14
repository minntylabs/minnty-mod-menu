// The game can only show one view at a time, so the vehicle is put high in the air
// above the player, with a camera of its own and a black wall behind it.
#include "vehicle/showroom.h"

#include "core/vectors.h"
#include "menu/message.h"

namespace {

constexpr DWORD kGiveUpAfter = 10000;
constexpr float kRadiansPerDegree = 3.14159265f / 180.0f;

constexpr float kHeight = 400.0f; // metres above the player: clear of any building
constexpr float kLens = 40.0f;    // degrees from top to bottom
constexpr float kLookDown = 12.0f; // degrees
constexpr float kTurnRate = 30.0f; // degrees a second
constexpr float kFirstHeading = 215.0f; // the front, from one side

// In vehicle sizes, from the middle of the vehicle
constexpr float kCameraDistance = 2.9f, kWallDistance = 1.5f;
// The vehicle is right of the middle of the screen, as the menu is on the left.
constexpr float kAside = 0.23f; // for each metre of the camera's distance
constexpr float kWallHalfWidth = 3.0f; // for each metre from the camera: enough for very wide screens

constexpr int kEveryControlGroup = 3;

// What was asked for since the last update, and what is being done about it
Hash wanted = 0, loading = 0;
DWORD giveUpAt = 0;
bool failed = false;

struct Show
{
	Vehicle vehicle = 0; // 0 while closed
	int camera = 0;
	Vector3 middle = {}, eye = {}, ahead = {}, right = {}, up = {};
	float size = 0.0f; // from the middle to the furthest corner
	float heading = kFirstHeading;
	Entity held = 0; // the player, or what they are in
	Vector3 heldVelocity = {};
} show;

void hold_player()
{
	const Ped ped = native::PLAYER_PED_ID();
	show.held = native::IS_PED_IN_ANY_VEHICLE(ped, false) ? native::GET_VEHICLE_PED_IS_IN(ped, false) : ped;
	show.heldVelocity = native::GET_ENTITY_VELOCITY(show.held);
	native::FREEZE_ENTITY_POSITION(show.held, true);
	native::SET_POLICE_IGNORE_PLAYER(native::PLAYER_ID(), true);
}

void let_player_go()
{
	native::SET_POLICE_IGNORE_PLAYER(native::PLAYER_ID(), false);
	if (!native::DOES_ENTITY_EXIST(show.held)) return;
	native::FREEZE_ENTITY_POSITION(show.held, false);
	set_velocity(show.held, show.heldVelocity);
}

void place_camera()
{
	const float tilt = kLookDown * kRadiansPerDegree, distance = show.size * kCameraDistance;
	show.ahead = make_vector(0.0f, std::cos(tilt), -std::sin(tilt));
	show.right = make_vector(1.0f, 0.0f, 0.0f);
	show.up = cross(show.right, show.ahead);
	const Vector3 target = show.middle - show.right * (distance * kAside);
	show.eye = target - show.ahead * distance;
	show.camera = native::CREATE_CAM_WITH_PARAMS(show.eye, kLens);
	native::POINT_CAM_AT_COORD(show.camera, target);
	native::RENDER_SCRIPT_CAMS(true);
}

void open(Hash model)
{
	Vector3 low = {}, high = {};
	native::GET_MODEL_DIMENSIONS(model, &low, &high);
	const Vector3 origin = native::GET_ENTITY_COORDS(native::PLAYER_PED_ID(), false) + make_vector(0.0f, 0.0f, kHeight);
	const Vehicle vehicle = native::CREATE_VEHICLE(model, origin.x, origin.y, origin.z, kFirstHeading);
	if (!vehicle)
	{
		failed = true;
		show_message("the game couldn't make that vehicle");
		return;
	}
	show = Show();
	show.vehicle = vehicle;
	native::FREEZE_ENTITY_POSITION(vehicle, true);
	native::SET_ENTITY_COLLISION(vehicle, false);
	native::SET_VEHICLE_DIRT_LEVEL(vehicle, 0.0f);

	// It turns around its origin, which needn't be halfway along it.
	const float width = std::max(std::fabs(low.x), std::fabs(high.x));
	const float reach = std::max(std::fabs(low.y), std::fabs(high.y));
	show.size = std::max(length(make_vector(width, reach, (high.z - low.z) / 2)), 1.0f);
	show.middle = origin + make_vector(0.0f, 0.0f, (low.z + high.z) / 2);
	hold_player();
	place_camera();
}

void close()
{
	if (!show.vehicle) return;
	native::RENDER_SCRIPT_CAMS(false);
	native::DESTROY_CAM(show.camera);
	native::DELETE_VEHICLE(&show.vehicle);
	let_player_go();
	show = Show();
}

void draw_wall()
{
	const float distance = show.size * (kCameraDistance + kWallDistance);
	const Vector3 centre = show.eye + show.ahead * distance;
	const Vector3 across = show.right * (distance * kWallHalfWidth), upward = show.up * (distance * kWallHalfWidth);
	const Vector3 a = centre - across - upward, b = centre + across - upward;
	const Vector3 c = centre + across + upward, d = centre - across + upward;
	native::DRAW_POLY(a, b, c, 0, 0, 0, 255);
	native::DRAW_POLY(a, c, d, 0, 0, 0, 255);
}

// One from each side of the camera and one from above, so that it looks the same at night
void light()
{
	auto shine = [](const Vector3 &from, float brightness) {
		const Vector3 at = show.middle + from * show.size;
		native::DRAW_LIGHT_WITH_RANGE(at.x, at.y, at.z, 255, 250, 240, show.size * 6.0f, brightness);
	};
	shine(show.right * 1.6f - show.ahead * 1.8f + show.up * 0.8f, 6.0f);
	shine(show.right * -1.6f - show.ahead * 1.8f + show.up * 0.8f, 6.0f);
	shine(show.up * 2.2f, 4.0f);
}

void present()
{
	for (int group = 0; group < kEveryControlGroup; group++) native::DISABLE_ALL_CONTROL_ACTIONS(group);
	native::HIDE_HUD_AND_RADAR_THIS_FRAME();
	show.heading = std::fmod(show.heading + kTurnRate * native::GET_FRAME_TIME(), 360.0f);
	native::SET_ENTITY_HEADING(show.vehicle, show.heading);
	draw_wall();
	light();
}

void stop_loading()
{
	if (loading) native::SET_MODEL_AS_NO_LONGER_NEEDED(loading);
	loading = 0;
}

void load(Hash model)
{
	if (loading != model)
	{
		stop_loading();
		loading = model;
		giveUpAt = GetTickCount() + kGiveUpAfter;
	}
	if (native::HAS_MODEL_LOADED(model))
	{
		open(model);
		stop_loading();
	} else if (GetTickCount() >= giveUpAt)
	{
		failed = true;
		show_message("the vehicle took too long to load");
		stop_loading();
	} else
		native::REQUEST_MODEL(model);
}

// Whether something else needs the screen, or the player has gone
bool interrupted()
{
	return native::IS_CUTSCENE_PLAYING() || native::IS_ENTITY_DEAD(native::PLAYER_PED_ID());
}

} // namespace

bool showroom_available()
{
	if (!interrupted() && native::IS_PLAYER_CONTROL_ON(native::PLAYER_ID())) return true;
	show_message("can't show a preview just now");
	return false;
}

void show_in_showroom(Hash model)
{
	wanted = model;
}

bool showroom_open()
{
	return show.vehicle != 0;
}

void update_showroom()
{
	const Hash model = wanted;
	wanted = 0;
	if (!model)
	{
		close();
		stop_loading();
		failed = false;
		return;
	}
	if (showroom_open() && interrupted())
	{
		close();
		failed = true; // until the preview is asked for again
	}
	if (!showroom_open() && !failed) load(model);
	if (showroom_open()) present();
}
