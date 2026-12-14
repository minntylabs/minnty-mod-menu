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
	page.top = std::max(page.selected - kRowsShown + 1, 0);
	pages.push_back(std::move(page));
}

void Menu::leave(int count)
{
	for (; count > 0 && pages.size() > 1; count--) pages.pop_back();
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
	if (!is_open()) return;
	if (pages.back().whileShown) pages.back().whileShown();
	draw();
}

void Menu::handle_keys()
{
	if (pressed_or_repeating(Key::Up)) move(-1);
	if (pressed_or_repeating(Key::Down)) move(1);
	if (pages.back().items[pages.back().selected].adjust)
	{
		if (pressed_or_repeating(Key::Left)) adjust(-1);
		if (pressed_or_repeating(Key::Right)) adjust(1);
	}
	else
	{
		if (pressed(Key::Left) && pages.size() > 1) go_back();
		if (pressed(Key::Right)) choose();
	}
	if (pressed(Key::Back) && pages.size() > 1) go_back();
	if (pressed(Key::BackOrClose)) go_back();
	if (pages.empty()) return;
	if (pressed(Key::Select)) choose();
	if (pressed(Key::Preview)) preview();
}

void Menu::go_back()
{
	play_sound("BACK");
	pages.pop_back();
}

void Menu::move(int by)
{
	Page &page = pages.back();
	const int count = static_cast<int>(page.items.size());
	page.selected = (page.selected + by + count) % count;
	page.top = std::clamp(page.top, std::max(page.selected - kRowsShown + 1, 0), page.selected);
	play_sound("NAV_UP_DOWN");
}

void Menu::adjust(int direction)
{
	const Page &page = pages.back();
	page.items[page.selected].adjust(direction);
}

void Menu::choose()
{
	play_sound("SELECT");
	// A copy, as entering another page moves this one in memory
	const Page &page = pages.back();
	std::function<void()> action = page.items[page.selected].choose;
	action();
}

void Menu::preview()
{
	const Page &page = pages.back();
	std::function<void()> action = page.items[page.selected].preview; // a copy, as above
	if (!action) return;
	play_sound("SELECT");
	action();
}

void Menu::draw() const
{
	const Page &page = pages.back();
	const int count = static_cast<int>(page.items.size());
	std::vector<Row> rows;
	for (int i = page.top; i < std::min(page.top + kRowsShown, count); i++)
	{
		const Item &item = page.items[i];
		const std::string label = item.changingLabel ? item.changingLabel() : item.label;
		if (item.shown)
			rows.push_back({label, item.shown->on ? "ON" : "OFF", !active(*item.shown)});
		else
			rows.push_back({label, item.value ? item.value() : ""});
	}
	const std::string position = page.longList ? std::to_string(page.selected + 1) + " / " + std::to_string(count) : "";
	draw_page(page.title, position, rows, page.selected - page.top, page.longList);
	if (!page.hint.empty()) draw_hint(page.hint, page.longList);
}
