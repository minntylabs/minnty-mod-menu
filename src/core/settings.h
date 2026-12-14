// Settings from MinntyModMenu.ini, beside the .asi.
#pragma once

#include <string>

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
float chaos_strength(); // these two replace ram_strength and crash_speed_loss during EXTRA CHAOS
float chaos_speed_loss();
float laser_aim_angle(); // how far to each side it looks for a vehicle, in degrees
float levitating_strength(); // 1 is normal
float super_jump_height(); // metres
float super_jump_speed(); // the most the stick can reach in the air, in metres a second
float super_run_speed(); // as a multiple of the normal one
