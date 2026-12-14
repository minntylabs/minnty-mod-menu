#include "menu/preset_ride_pages.h"

#include "menu/page_item.h"
#include "menu/vehicle_pages.h"
#include "world/preset_rides.h"
#include "world/weather.h"

namespace {

Page vehicle_page(Menu &menu, int index)
{
	auto set = [index](Hash vehicle) {
		presetRides[index].vehicle = vehicle;
		save_preset_ride(index);
	};
	Page page = vehicle_types_page(menu, "VEHICLE", "CHOOSE IT", [&menu, set](Hash vehicle) {
		set(vehicle);
		menu.leave(2);
	});
	page.items.insert(page.items.begin(), {"NO VEHICLE", [&menu, set] {
		set(0);
		menu.leave(1);
	}});
	return page;
}

Page time_page(Menu &menu, int index)
{
	Page page = {"TIME", {}, true};
	for (int hour : ride_hours())
	{
		if (hour == presetRides[index].hour) page.selected = static_cast<int>(page.items.size());
		page.items.push_back({ride_hour_name(hour), [&menu, index, hour] {
			presetRides[index].hour = hour;
			save_preset_ride(index);
			menu.leave(1);
		}});
	}
	return page;
}

Page weather_page(Menu &menu, int index)
{
	Page page = {"WEATHER", {}, true};
	auto add = [&](const std::string &type) {
		if (type == presetRides[index].weather) page.selected = static_cast<int>(page.items.size());
		page.items.push_back({ride_weather_name(type), [&menu, index, type] {
			presetRides[index].weather = type;
			save_preset_ride(index);
			menu.leave(1);
		}});
	};
	add(""); // no change
	for (const Weather &weather : weathers()) add(weather.type);
	return page;
}

Page preset_ride_page(Menu &menu, int index)
{
	Item vehicle = page_item(menu, "VEHICLE", [&menu, index] { return vehicle_page(menu, index); });
	vehicle.value = [index] { return ride_vehicle_name(presetRides[index].vehicle); };
	Item time = page_item(menu, "TIME", [&menu, index] { return time_page(menu, index); });
	time.value = [index] { return ride_hour_name(presetRides[index].hour); };
	Item weather = page_item(menu, "WEATHER", [&menu, index] { return weather_page(menu, index); });
	weather.value = [index] { return ride_weather_name(presetRides[index].weather); };
	return {"PRESET RIDE " + std::to_string(index + 1), {
		{"START", [index] { start_preset_ride(presetRides[index]); }},
		vehicle, time, weather,
	}};
}

} // namespace

Page preset_rides_page(Menu &menu)
{
	Page page = {"PRESET RIDES", {}, true};
	for (int i = 0; i < kPresetRideCount; i++)
	{
		Item item = page_item(menu, "", [&menu, i] { return preset_ride_page(menu, i); });
		item.changingLabel = [i] { return std::to_string(i + 1) + ": " + describe(presetRides[i]); };
		page.items.push_back(item);
	}
	return page;
}
