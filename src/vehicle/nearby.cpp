#include "vehicle/nearby.h"

#include "core/vectors.h"

std::vector<Vehicle> vehicles_near(Vehicle vehicle, float metres)
{
	constexpr int kMaxVehicles = 1024;
	static int all[kMaxVehicles];
	const int count = shv::getAllVehicles(all, kMaxVehicles);
	const Vector3 here = native::GET_ENTITY_COORDS(vehicle, false);
	std::vector<Vehicle> found;
	for (int i = 0; i < count; i++)
		if (all[i] != vehicle && length(native::GET_ENTITY_COORDS(all[i], false) - here) < metres &&
			!native::IS_THIS_MODEL_A_TRAIN(native::GET_ENTITY_MODEL(all[i])))
			found.push_back(all[i]);
	return found;
}
