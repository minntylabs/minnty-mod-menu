// Moving around the menu. What is in it is decided in pages.cpp, and how it
// looks in menu_drawing.cpp.
#pragma once

#include "core/switches.h"

#include <functional>
#include <string>
#include <vector>

struct Item
{
	std::string label;
	std::function<void()> choose;
	const Switch *shown = nullptr; // whose ON or OFF to show beside it
	std::function<std::string()> value = nullptr; // or else this, if any
	std::function<void(int)> adjust = nullptr; // for left and right: -1 or 1
	std::function<std::string()> changingLabel = nullptr; // instead of `label`, if any
	std::function<void()> preview = nullptr; // for the preview button, if any
};

struct Page
{
	std::string title;
	std::vector<Item> items; // at least one
	bool longList = false;   // wider, with the position in the title
	int selected = 0;
	int top = 0; // the first item on the screen
	std::string hint = ""; // shown beside the page, if any
	std::function<void()> whileShown = nullptr; // called every frame that it is showing
};

class Menu
{
public:
	explicit Menu(std::function<Page()> makeMainPage);

	// Goes into a further page. Going back returns to the present one.
	void enter(Page page);

	// Goes back this many pages, for an item that is done once it is chosen. Never
	// closes the menu.
	void leave(int count);

	// Called once a frame.
	void update();

	bool is_open() const { return !pages.empty(); }

private:
	void handle_keys();
	void go_back();
	void move(int by);
	void adjust(int direction);
	void choose();
	void preview();
	void draw() const;

	std::function<Page()> makeMainPage;
	std::vector<Page> pages; // the one showing is last; none when closed
};
