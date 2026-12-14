// What the menu looks like.
#pragma once

#include <string>
#include <vector>

struct Row
{
	std::string text;
	std::string value; // at the right
	bool faint = false; // the value
};

// `note` goes at the right of the title. `longList` gives a
// wider panel, for the names of vehicles.
void draw_page(const std::string &title, const std::string &note, const std::vector<Row> &rows, int active, bool longList);

// Beside the title of the page, which is wider for a long list.
void draw_hint(const std::string &text, bool longList);

void draw_message(const std::string &text);
