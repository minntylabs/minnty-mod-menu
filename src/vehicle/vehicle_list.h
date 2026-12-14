// The vehicles that can be spawned, by type and under their names in the game.
#pragma once

#include "core/natives.h"

#include <string>
#include <vector>

struct ListedVehicle
{
	std::string name;
	Hash model;
};

struct VehicleType
{
	std::string name;
	std::vector<ListedVehicle> vehicles; // in alphabetical order
};

// Leaves out empty types, and vehicles missing from the installed game.
const std::vector<VehicleType> &vehicle_types();

// As in those lists. Empty if it isn't in them.
std::string vehicle_name(Hash model);
