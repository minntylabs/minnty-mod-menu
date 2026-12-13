// Settings from MinntyModMenu.ini, beside the .asi.
#pragma once

#include <string>

// Whether the game may make the controller vibrate. Read when the game starts.
bool controller_vibration();

// Read afresh each time, so it can be changed while playing.
std::string rainy_ride_motorbike();
float launch_angle(); // degrees above the ground
float launch_boost(); // the fraction added to the speed
float air_steering(); // degrees a second at full left or right
float nitro_top_speed(); // as a multiple of the normal one
float nitro_seconds(); // from the normal top speed to the boosted one
float ram_strength(); // 1 is normal, as for crash_damage
float crash_damage();
float crash_speed_loss(); // the fraction lost in a normal collision
