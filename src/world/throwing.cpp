#include "world/throwing.h"

#include "core/vectors.h"

#include <algorithm>
#include <vector>

namespace {

constexpr int kLimpFor = 4000; // ms
constexpr DWORD kGiveUpAfter = 400;

// People can only be thrown once they have gone limp, which takes a frame or more.
struct Waiting
{
	Ped person;
	Vector3 velocity;
	DWORD until;
};

std::vector<Waiting> waiting;

// Whether there is nothing more to do
bool thrown(const Waiting &each)
{
	if (!native::DOES_ENTITY_EXIST(each.person) || GetTickCount() >= each.until) return true;
	if (!native::IS_PED_RAGDOLL(each.person) && !native::IS_ENTITY_DEAD(each.person)) return false;
	set_velocity(each.person, each.velocity);
	return true;
}

} // namespace

Entity throwable(Entity hit)
{
	if (!hit || !native::DOES_ENTITY_EXIST(hit)) return 0;
	if (native::IS_ENTITY_A_PED(hit))
	{
		if (!native::IS_PED_IN_ANY_VEHICLE(hit, false)) return hit;
		hit = native::GET_VEHICLE_PED_IS_IN(hit, false);
	}
	if (!hit || !native::IS_ENTITY_A_VEHICLE(hit)) return 0;
	return native::IS_THIS_MODEL_A_TRAIN(native::GET_ENTITY_MODEL(hit)) ? 0 : hit;
}

void throw_into_air(Entity entity, const Vector3 &velocity)
{
	if (native::IS_ENTITY_A_PED(entity))
	{
		constexpr int kNormal = 0;
		native::SET_PED_TO_RAGDOLL(entity, kLimpFor, kLimpFor, kNormal);
		waiting.push_back({entity, velocity, GetTickCount() + kGiveUpAfter});
		return;
	}
	native::ACTIVATE_PHYSICS(entity); // parked ones are at rest, and would ignore it
	set_velocity(entity, velocity);
}

void update_throwing()
{
	waiting.erase(std::remove_if(waiting.begin(), waiting.end(), thrown), waiting.end());
}
