#include "core/noise.h"

#include <windows.h>

#include <cmath>
#include <cstdint>

// From 0 to 1, and always the same for the same whole number
static float scrambled(int number)
{
	std::uint32_t n = static_cast<std::uint32_t>(number) * 0x9E3779B1u;
	n = (n ^ (n >> 15)) * 0x85EBCA77u;
	n = (n ^ (n >> 13)) * 0xC2B2AE3Du;
	return static_cast<float>((n ^ (n >> 16)) & 0xFFFF) / 65535.0f;
}

float noise(float at)
{
	const float whole = std::floor(at);
	const float part = at - whole;
	const int number = static_cast<int>(whole);
	const float blend = part * part * (3.0f - 2.0f * part);
	return scrambled(number) * (1.0f - blend) + scrambled(number + 1) * blend;
}

float clock_seconds()
{
	return static_cast<float>(GetTickCount() % 300000) / 1000.0f;
}
