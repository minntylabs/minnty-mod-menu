#include "core/settings.h"

#include "core/files.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

static std::string ini_file()
{
	return file_beside_module(".ini");
}

// Falls back on `normal` if the setting is missing or not a number.
static float read_number(const char *section, const char *name, float normal, float highest)
{
	char text[32];
	GetPrivateProfileStringA(section, name, "", text, sizeof text, ini_file().c_str());
	char *end;
	float value = strtof(text, &end);
	return end == text || !std::isfinite(value) ? normal : std::clamp(value, 0.0f, highest);
}

std::string rainy_ride_motorbike()
{
	char model[64];
	GetPrivateProfileStringA("RainyRide", "Motorbike", "BATI", model, sizeof model, ini_file().c_str());
	return model;
}

float launch_angle()
{
	return read_number("Launch", "Angle", 30.0f, 75.0f);
}

float launch_boost()
{
	return read_number("Launch", "Boost", 50.0f, 300.0f) / 100.0f;
}

float air_steering()
{
	return read_number("Launch", "Steering", 45.0f, 180.0f);
}

float nitro_top_speed()
{
	return std::max(read_number("Boost", "TopSpeed", 200.0f, 400.0f), 100.0f) / 100.0f;
}

float nitro_seconds()
{
	return std::max(read_number("Boost", "Seconds", 5.5f, 60.0f), 1.0f);
}

float ram_strength()
{
	return read_number("KnockAside", "Strength", 1.0f, 10.0f);
}

float crash_damage()
{
	return read_number("KnockAside", "Damage", 1.0f, 10.0f);
}

float crash_speed_loss()
{
	return read_number("KnockAside", "SpeedLoss", 10.0f, 50.0f) / 100.0f;
}

float chaos_strength()
{
	return read_number("ExtraChaos", "Strength", 4.0f, 10.0f);
}

float chaos_speed_loss()
{
	return read_number("ExtraChaos", "SpeedLoss", 2.0f, 50.0f) / 100.0f;
}

float laser_aim_angle()
{
	return read_number("Laser", "AimAngle", 15.0f, 60.0f);
}

float levitating_strength()
{
	return read_number("LevitatingGun", "Strength", 1.0f, 3.0f);
}

float super_jump_height()
{
	return read_number("SuperJump", "Height", 30.0f, 200.0f);
}

float super_jump_speed()
{
	return read_number("SuperJump", "Speed", 40.0f, 100.0f);
}

float super_run_speed()
{
	return std::max(read_number("SuperRun", "Speed", 3.5f, 10.0f), 1.0f);
}
