// A model can take a moment to load from disk. That is waited for a frame at a
// time, so that everything else carries on meanwhile.
#include "vehicle/spawner.h"

#include "core/switches.h"
#include "core/vectors.h"
#include "menu/message.h"

namespace {

constexpr DWORD kGiveUpAfter = 10000;
constexpr float kGap = 1.5f; // metres, between the player and the new vehicle
constexpr int kDriversSeat = -1;

Hash waitingFor = 0;
DWORD giveUpAt = 0;

float half_length(Hash model)
{
	Vector3 low = {}, high = {};
	native::GET_MODEL_DIMENSIONS(model, &low, &high);
	return (high.y - low.y) / 2;
}

// In front of the player, or of the vehicle they are in, and clear of both.
Vector3 place_in_front(Ped ped, Hash model)
{
	Entity from = ped;
	float distance = half_length(model) + kGap;
	if (native::IS_PED_IN_ANY_VEHICLE(ped, false))
	{
		from = native::GET_VEHICLE_PED_IS_IN(ped, false);
		distance += half_length(native::GET_ENTITY_MODEL(from));
	}
	return native::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(from, 0.0f, distance, 0.0f);
}

void create(Hash model)
{
	Ped ped = native::PLAYER_PED_ID();
	const bool seated = active(switches::startInSeat);
	const bool onFoot = !native::IS_PED_IN_ANY_VEHICLE(ped, false);
	// Around the player if they are to sit in it, as there is sure to be room
	Vector3 place = seated && onFoot ? native::GET_ENTITY_COORDS(ped, false) : place_in_front(ped, model);
	Vehicle vehicle = native::CREATE_VEHICLE(model, place.x, place.y, place.z, native::GET_ENTITY_HEADING(ped));
	if (!vehicle)
	{
		show_message("the game couldn't make that vehicle");
		return;
	}
	native::SET_VEHICLE_ON_GROUND_PROPERLY(vehicle);
	native::SET_VEHICLE_DIRT_LEVEL(vehicle, 0.0f);
	if (seated)
	{
		native::SET_PED_INTO_VEHICLE(ped, vehicle, kDriversSeat);
		native::SET_VEHICLE_ENGINE_ON(vehicle, true, true, false);
	}
	// Lets the game clear it away once it has been left behind.
	native::SET_VEHICLE_AS_NO_LONGER_NEEDED(&vehicle);
}

void stop_waiting()
{
	native::SET_MODEL_AS_NO_LONGER_NEEDED(waitingFor);
	waitingFor = 0;
}

} // namespace

// The game's hashing method, known as Jenkins one-at-a-time.
Hash model_called(const std::string &name)
{
	Hash hash = 0;
	for (unsigned char letter : name)
	{
		hash += letter >= 'A' && letter <= 'Z' ? letter + ('a' - 'A') : letter;
		hash += hash << 10;
		hash ^= hash >> 6;
	}
	hash += hash << 3;
	hash ^= hash >> 11;
	return hash + (hash << 15);
}

bool spawn_vehicle(Hash model)
{
	if (!native::IS_MODEL_IN_CDIMAGE(model) || !native::IS_MODEL_A_VEHICLE(model)) return false;
	if (waitingFor && waitingFor != model) stop_waiting();
	waitingFor = model;
	giveUpAt = GetTickCount() + kGiveUpAfter;
	return true;
}

void update_spawner()
{
	if (!waitingFor) return;
	if (native::HAS_MODEL_LOADED(waitingFor))
	{
		create(waitingFor);
		stop_waiting();
	} else if (GetTickCount() >= giveUpAt)
	{
		show_message("the vehicle took too long to load");
		stop_waiting();
	} else
		native::REQUEST_MODEL(waitingFor);
}
