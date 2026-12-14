// Starts the menu in the game, and runs it once a frame.
#include "controller/controller.h"
#include "core/choices.h"
#include "core/files.h"
#include "core/levels.h"
#include "core/script_hook.h"
#include "core/switches.h"
#include "guns/special_guns.h"
#include "laser/laser.h"
#include "menu/keyboard.h"
#include "menu/menu.h"
#include "menu/message.h"
#include "menu/pages.h"
#include "player/fall_protection.h"
#include "player/foot_radio.h"
#include "player/helmet.h"
#include "player/player.h"
#include "player/super_jump.h"
#include "player/super_run.h"
#include "player/weapons.h"
#include "repairs/self_radio_rest.h"
#include "repairs/startup_freeze.h"
#include "vehicle/adverts.h"
#include "vehicle/auto_camera.h"
#include "vehicle/bike_view.h"
#include "vehicle/driving.h"
#include "vehicle/protection.h"
#include "vehicle/radio.h"
#include "vehicle/showroom.h"
#include "vehicle/spawner.h"
#include "world/clock.h"
#include "world/preset_rides.h"
#include "world/throwing.h"
#include "world/weather.h"

static void run()
{
	load_switches();
	load_levels();
	load_choices();
	load_preset_rides();
	start_controller();
	let_self_radio_rest();
	Menu menu([&menu] { return main_page(menu); });
	for (;;)
	{
		menu.update();
		update_controller(menu.is_open());
		update_showroom(); // before anything that it stands in the way of
		update_spawner();
		update_player();
		const bool playing = !showroom_open();
		if (playing)
		{
			update_super_jump();
			update_super_run();
		}
		update_fall_protection();
		update_weapons();
		update_protection();
		update_helmet();
		update_throwing();
		if (playing)
		{
			update_driving();
			update_special_guns();
		}
		update_laser(); // after everything that fires it
		update_adverts();
		update_radio();
		update_foot_radio();
		update_auto_camera();
		update_bike_view();
		update_clock();
		update_weather();
		update_message();
		shv::wait(0); // until the next frame
	}
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		if (!shv::load()) return FALSE;
		remember_module(module);
		repair_startup_freeze();
		shv::registerScript(module, run);
		shv::registerKeyboardHandler(on_key);
	} else if (reason == DLL_PROCESS_DETACH && shv::unregisterScript)
	{
		shv::unregisterScript(module);
		shv::unregisterKeyboardHandler(on_key);
	}
	return TRUE;
}
