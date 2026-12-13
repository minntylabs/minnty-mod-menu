#include "menu/message.h"

#include "menu/menu_drawing.h"

#include <windows.h>

namespace {

constexpr DWORD kShownFor = 2500;

std::string shown;
DWORD hideAt = 0;

} // namespace

void show_message(const std::string &text)
{
	shown = text;
	hideAt = GetTickCount() + kShownFor;
}

void update_message()
{
	if (shown.empty()) return;
	if (GetTickCount() >= hideAt)
		shown.clear();
	else
		draw_message(shown);
}
