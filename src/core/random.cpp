#include "core/random.h"

#include <windows.h>

#include <random>

float random_between(float low, float high)
{
	static std::mt19937 source(GetTickCount());
	return std::uniform_real_distribution<float>(low, high)(source);
}
