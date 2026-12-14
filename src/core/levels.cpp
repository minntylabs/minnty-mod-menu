#include "core/levels.h"

#include "core/files.h"

#include <algorithm>
#include <string>

namespace {

constexpr char kSection[] = "Levels";

Level *const all[] = {&levels::laserVolume};

std::string saved_file()
{
	return file_beside_module("Switches.ini"); // along with the switches
}

} // namespace

void load_levels()
{
	const std::string file = saved_file();
	for (Level *each : all)
		each->percent = std::clamp(static_cast<int>(GetPrivateProfileIntA(kSection, each->savedAs, each->percent, file.c_str())), 0, 100);
}

void change(Level &which, int by)
{
	which.percent = std::clamp(which.percent + by, 0, 100);
	WritePrivateProfileStringA(kSection, which.savedAs, std::to_string(which.percent).c_str(), saved_file().c_str());
}
