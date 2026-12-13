#include "world/rainy_ride.h"

#include "core/natives.h"
#include "core/settings.h"
#include "menu/message.h"
#include "vehicle/spawner.h"
#include "world/clock.h"
#include "world/weather.h"

void start_rainy_ride()
{
	std::string done = go_to_next_six() == 6 ? "6 AM, rain" : "6 PM, rain";
	set_weather("RAIN");

	// true: climbing into one counts as being in it
	if (!native::IS_PED_IN_ANY_VEHICLE(native::PLAYER_PED_ID(), true))
	{
		std::string motorbike = rainy_ride_motorbike();
		done += spawn_vehicle(model_called(motorbike)) ? ", motorbike" : " (no vehicle called " + motorbike + ")";
	}
	show_message(done);
}
