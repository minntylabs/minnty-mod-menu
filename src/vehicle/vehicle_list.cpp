#include "vehicle/vehicle_list.h"

#include "core/game_text.h"

#include <algorithm>
#include <map>

namespace {

struct KnownVehicle
{
	const char *code;
	Hash model;
};

constexpr KnownVehicle kKnown[] = {
#include "data/vehicles.inc"
};

// In the order of the game's own numbers for them
constexpr const char *kTypeNames[] = {
	"COMPACTS", "SEDANS", "SUVS", "COUPES", "MUSCLE", "SPORTS CLASSICS", "SPORTS", "SUPER",
	"MOTORCYCLES", "OFF-ROAD", "INDUSTRIAL", "UTILITY", "VANS", "BICYCLES", "BOATS", "HELICOPTERS",
	"PLANES", "SERVICE", "EMERGENCY", "MILITARY", "COMMERCIAL", "TRAINS", "OPEN WHEEL",
};
constexpr int kTypeCount = sizeof kTypeNames / sizeof *kTypeNames;
constexpr int kTrains = 21; // they need rails, and crash the game if made like this

std::string upper(std::string text)
{
	for (char &letter : text)
		if (letter >= 'a' && letter <= 'z') letter -= 'a' - 'A';
	return text;
}

std::string name_in_game(const KnownVehicle &vehicle)
{
	return game_text(native::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL(vehicle.model), vehicle.code);
}

std::vector<ListedVehicle> listed(const std::vector<const KnownVehicle *> &group)
{
	std::vector<std::string> names;
	std::map<std::string, int> uses;
	for (const KnownVehicle *each : group)
	{
		names.push_back(name_in_game(*each));
		uses[upper(names.back())]++;
	}
	std::vector<ListedVehicle> result;
	for (size_t i = 0; i < group.size(); i++)
	{
		const bool shared = uses[upper(names[i])] > 1;
		result.push_back({shared ? names[i] + " (" + group[i]->code + ")" : names[i], group[i]->model});
	}
	std::sort(result.begin(), result.end(), [](const ListedVehicle &a, const ListedVehicle &b) {
		return upper(a.name) < upper(b.name);
	});
	return result;
}

std::vector<VehicleType> build()
{
	std::vector<const KnownVehicle *> groups[kTypeCount];
	for (const KnownVehicle &each : kKnown)
	{
		if (!native::IS_MODEL_IN_CDIMAGE(each.model) || !native::IS_MODEL_A_VEHICLE(each.model)) continue;
		int type = native::GET_VEHICLE_CLASS_FROM_NAME(each.model);
		if (type >= 0 && type < kTypeCount && type != kTrains) groups[type].push_back(&each);
	}
	std::vector<VehicleType> types;
	for (int i = 0; i < kTypeCount; i++)
		if (!groups[i].empty()) types.push_back({kTypeNames[i], listed(groups[i])});
	return types;
}

} // namespace

const std::vector<VehicleType> &vehicle_types()
{
	static const std::vector<VehicleType> types = build();
	return types;
}

std::string vehicle_name(Hash model)
{
	for (const VehicleType &type : vehicle_types())
		for (const ListedVehicle &vehicle : type.vehicles)
			if (vehicle.model == model) return vehicle.name;
	return "";
}
