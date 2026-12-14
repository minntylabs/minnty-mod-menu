#include "menu/vehicle_pages.h"

#include "menu/page_item.h"
#include "vehicle/vehicle_list.h"

static Page vehicles_of_type_page(const VehicleType &type, const std::function<void(Hash)> &choose)
{
	Page page = {type.name, {}, true};
	for (const ListedVehicle &vehicle : type.vehicles)
		page.items.push_back({vehicle.name, [choose, model = vehicle.model] { choose(model); }});
	return page;
}

Page vehicle_types_page(Menu &menu, const std::string &title, std::function<void(Hash)> choose)
{
	Page page = {title, {}, true};
	for (const VehicleType &type : vehicle_types())
		page.items.push_back(page_item(menu, type.name, [&type, choose] { return vehicles_of_type_page(type, choose); }));
	if (page.items.empty()) page.items.push_back({"NONE FOUND", [] {}});
	return page;
}
