#include "menu/menu.h"

#include "core/natives.h"
#include "menu/keyboard.h"
#include "menu/menu_drawing.h"

#include <algorithm>

namespace {

constexpr int kRowsShown = 18; // the most that fit

void play_sound(const char *name)
{
	native::PLAY_SOUND_FRONTEND(-1, name, "HUD_FRONTEND_DEFAULT_SOUNDSET");
}

} // namespace

Menu::Menu(std::function<Page()> makeMainPage) : makeMainPage(std::move(makeMainPage)) {}

void Menu::enter(Page page)
{
	pages.push_back(std::move(page));
}

void Menu::update()
{
	if (pressed(Key::Close)) pages.clear();
	if (pages.empty())
	{
		const bool open = pressed(Key::Open);
		forget_presses();
		if (!open) return;
		enter(makeMainPage());
	}
	pressed(Key::Open); // does nothing while open, nor later
	handle_keys();
	if (is_open()) draw();
}

void Menu::handle_keys()
{
	const int screenful = kRowsShown - 1; // one row stays in view
	if (pressed_or_repeating(Key::Up)) move(-1, true);
	if (pressed_or_repeating(Key::Down)) move(1, true);
	if (pages.back().longList)
	{
		if (pressed_or_repeating(Key::Left)) move(-screenful, false);
		if (pressed_or_repeating(Key::Right)) move(screenful, false);
	}
	if (pressed(Key::Back) && pages.size() > 1) go_back();
	if (pressed(Key::BackOrClose)) go_back();
	if (!pages.empty() && pressed(Key::Select)) choose();
}

void Menu::go_back()
{
	play_sound("BACK");
	pages.pop_back();
}

void Menu::move(int by, bool wrap)
{
	Page &page = pages.back();
	const int count = static_cast<int>(page.items.size());
	const int wanted = page.selected + by;
	page.selected = wrap ? (wanted + count) % count : std::clamp(wanted, 0, count - 1);
	page.top = std::clamp(page.top, std::max(page.selected - kRowsShown + 1, 0), page.selected);
	play_sound("NAV_UP_DOWN");
}

void Menu::choose()
{
	play_sound("SELECT");
	// A copy, as entering another page moves this one in memory
	const Page &page = pages.back();
	std::function<void()> action = page.items[page.selected].choose;
	action();
}

void Menu::draw() const
{
	const Page &page = pages.back();
	const int count = static_cast<int>(page.items.size());
	std::vector<Row> rows;
	for (int i = page.top; i < std::min(page.top + kRowsShown, count); i++)
		rows.push_back({page.items[i].label, page.items[i].shown ? &page.items[i].shown->on : nullptr});
	const std::string position = page.longList ? std::to_string(page.selected + 1) + " / " + std::to_string(count) : "";
	draw_page(page.title, position, rows, page.selected - page.top, page.longList);
}
