#include "menu/vehicle_pages.h"

#include "menu/page_item.h"
#include "vehicle/showroom.h"
#include "vehicle/vehicle_list.h"

namespace {

using Choose = std::function<void(Hash)>;

Page preview_page(Menu &menu, const ListedVehicle &vehicle, const std::string &chooseLabel, const Choose &choose)
{
	Page page = {vehicle.name, {}, true};
	page.items.push_back({chooseLabel, [&menu, choose, model = vehicle.model] {
		menu.leave(1); // first, as `choose` may leave the list too
		choose(model);
	}});
	page.whileShown = [model = vehicle.model] { show_in_showroom(model); };
	return page;
}

Page vehicles_of_type_page(Menu &menu, const VehicleType &type, const std::string &chooseLabel, const Choose &choose)
{
	Page page = {type.name, {}, true};
	page.hint = "PREVIEW: START + A, or number pad 9";
	for (const ListedVehicle &vehicle : type.vehicles)
	{
		Item item = {vehicle.name, [choose, model = vehicle.model] { choose(model); }};
		item.preview = [&menu, &vehicle, chooseLabel, choose] {
			if (showroom_available()) menu.enter(preview_page(menu, vehicle, chooseLabel, choose));
		};
		page.items.push_back(item);
	}
	return page;
}

} // namespace

Page vehicle_types_page(Menu &menu, const std::string &title, const std::string &chooseLabel, Choose choose)
{
	Page page = {title, {}, true};
	for (const VehicleType &type : vehicle_types())
		page.items.push_back(page_item(menu, type.name, [&menu, &type, chooseLabel, choose] {
			return vehicles_of_type_page(menu, type, chooseLabel, choose);
		}));
	if (page.items.empty()) page.items.push_back({"NONE FOUND", [] {}});
	return page;
}
