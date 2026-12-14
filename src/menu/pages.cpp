#include "menu/pages.h"

#include "core/choices.h"
#include "core/levels.h"
#include "guns/special_guns.h"
#include "laser/laser_sound.h"
#include "menu/message.h"
#include "player/player.h"
#include "player/radio_station.h"
#include "player/weapons.h"
#include "vehicle/radio.h"
#include "vehicle/spawner.h"
#include "vehicle/vehicle_list.h"
#include "world/clock.h"
#include "world/rainy_ride.h"
#include "world/weather.h"

namespace {

Item switch_item(Switch &which)
{
	return {which.label, [&which] { flip(which); }, &which};
}

// Left and right change it, and so does choosing it, which starts again after 100%.
// `changed` is called after each change.
Item level_item(Level &which, void (*changed)())
{
	constexpr int kStep = 10;
	auto change_by = [&which, changed](int percent) {
		change(which, percent);
		changed();
	};
	return {which.label, [&which, change_by] { change_by(which.percent < 100 ? kStep : -100); }, nullptr,
	        [&which] { return "< " + std::to_string(which.percent) + "% >"; },
	        [change_by](int direction) { change_by(direction * kStep); }};
}

// Left and right go through the choices, and so does choosing it.
Item choice_item(Choice &which)
{
	return {which.label, [&which] { change(which, 1); }, nullptr,
	        [&which] { return std::string("< ") + which.names[which.chosen] + " >"; },
	        [&which](int direction) { change(which, direction); }};
}

// `makePage` is only called when the item is chosen.
template <typename MakePage>
Item page_item(Menu &menu, const std::string &label, MakePage makePage)
{
	return {label, [&menu, makePage] { menu.enter(makePage()); }};
}

Page player_page()
{
	return {"PLAYER", {
		switch_item(switches::playerInvincible),
		switch_item(switches::neverWanted),
		{"LOSE A WANTED STAR", lose_a_star},
		switch_item(switches::superJump),
		switch_item(switches::superRun),
	}};
}

Page weapon_page()
{
	return {"WEAPON", {
		switch_item(switches::allWeapons),
		{"GIVE ALL NOW", [] {
			give_all_weapons();
			show_message("all weapons given");
		}},
		switch_item(switches::laserGun),
		switch_item(switches::levitatingGun),
		{"EQUIP LASER GUN", equip_laser_gun},
		{"EQUIP LEVITATING GUN", equip_levitating_gun},
		choice_item(choices::laserColour),
		level_item(levels::laserVolume, sample_laser_sound),
	}};
}

Page vehicles_of_type_page(const VehicleType &type)
{
	Page page = {type.name, {}, true};
	for (const ListedVehicle &vehicle : type.vehicles)
		page.items.push_back({vehicle.name, [model = vehicle.model] { spawn_vehicle(model); }});
	return page;
}

Page spawner_page(Menu &menu)
{
	Page page = {"SPAWN A VEHICLE", {}, true};
	for (const VehicleType &type : vehicle_types())
		page.items.push_back(page_item(menu, type.name, [&type] { return vehicles_of_type_page(type); }));
	if (page.items.empty()) page.items.push_back({"NONE FOUND", [] {}});
	return page;
}

Page vehicle_page(Menu &menu)
{
	return {"VEHICLE", {
		page_item(menu, "SPAWN A VEHICLE", [&menu] { return spawner_page(menu); }),
		switch_item(switches::startInSeat),
		switch_item(switches::vehicleInvincible),
		switch_item(switches::seatBelt),
		switch_item(switches::jump),
		switch_item(switches::boost),
		switch_item(switches::knockAside),
		switch_item(switches::extraChaos),
		switch_item(switches::laser),
		choice_item(choices::laserColour),
		level_item(levels::laserVolume, sample_laser_sound),
	}};
}

Page time_page()
{
	return {"TIME", {
		{"HOUR FORWARD", go_forward_an_hour},
		{"HOUR BACK", go_back_an_hour},
		switch_item(switches::stopClock),
	}};
}

Page weather_page()
{
	Page page = {"WEATHER", {switch_item(switches::keepWeather)}};
	for (const Weather &weather : weathers())
		page.items.push_back({weather.name, [type = weather.type] { set_weather(type); }});
	return page;
}

Page misc_page()
{
	return {"MISC", {
		{"NEXT RADIO TRACK", skip_radio_track},
		switch_item(switches::selfRadioFirst),
		switch_item(switches::skipAdverts),
		switch_item(switches::alwaysOnRadio),
		{"STATION", [] { change_radio_station(1); }, nullptr,
		 [] { return "< " + radio_station_name() + " >"; }, change_radio_station},
		switch_item(switches::autoCamera),
	}};
}

} // namespace

Page main_page(Menu &menu)
{
	return {"MINNTY MOD MENU", {
		{"RAINY RIDE", start_rainy_ride},
		page_item(menu, "PLAYER", player_page),
		page_item(menu, "WEAPON", weapon_page),
		page_item(menu, "VEHICLE", [&menu] { return vehicle_page(menu); }),
		page_item(menu, "TIME", time_page),
		page_item(menu, "WEATHER", weather_page),
		page_item(menu, "MISC", misc_page),
	}};
}
