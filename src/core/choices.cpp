#include "core/choices.h"

#include "core/files.h"

#include <string>

namespace {

constexpr char kSection[] = "Choices";

Choice *const all[] = {&choices::laserColour};

std::string saved_file()
{
	return file_beside_module("Switches.ini"); // along with the switches
}

} // namespace

// Saved by name, so that the list can be added to or put in another order.
void load_choices()
{
	const std::string file = saved_file();
	for (Choice *each : all)
	{
		char name[32];
		GetPrivateProfileStringA(kSection, each->savedAs, "", name, sizeof name, file.c_str());
		for (int i = 0; i < each->count; i++)
			if (name == std::string(each->names[i])) each->chosen = i;
	}
}

void change(Choice &which, int by)
{
	which.chosen = ((which.chosen + by) % which.count + which.count) % which.count;
	WritePrivateProfileStringA(kSection, which.savedAs, which.names[which.chosen], saved_file().c_str());
}
