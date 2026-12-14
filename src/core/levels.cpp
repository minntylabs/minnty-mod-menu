#include "core/levels.h"

#include "core/files.h"

#include <algorithm>
#include <string>

namespace {

constexpr char kSection[] = "Levels";

Level *const all[] = {&levels::laserVolume, &levels::bikeView};

std::string saved_file()
{
	return file_beside_module("Switches.ini"); // along with the switches
}

} // namespace

void load_levels()
{
	const std::string file = saved_file();
	for (Level *each : all)
		each->amount = std::clamp(static_cast<int>(GetPrivateProfileIntA(kSection, each->savedAs, each->amount, file.c_str())), 0, each->highest);
}

void change(Level &which, int by)
{
	which.amount = std::clamp(which.amount + by, 0, which.highest);
	WritePrivateProfileStringA(kSection, which.savedAs, std::to_string(which.amount).c_str(), saved_file().c_str());
}
