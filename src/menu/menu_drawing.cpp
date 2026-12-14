#include "menu/menu_drawing.h"

#include "core/natives.h"

namespace {

// Positions are in units of a 1280 x 720 screen, whatever its real size.
constexpr float kScreenWidth = 1280.0f, kScreenHeight = 720.0f;

struct Colour
{
	int r, g, b, alpha = 255;
};
constexpr Colour kLightBlue = {125, 205, 255};
constexpr Colour kPanel = {22, 24, 28, 195};
constexpr Colour kWhite = {245, 245, 245};
constexpr Colour kBlack = {0, 0, 0};
constexpr Colour kOff = {145, 148, 152}, kOffHighlighted = {50, 75, 95};

struct Box
{
	float left, top, width, height;
};

struct Font
{
	int id;
	float scale;
};
constexpr Font kTitleFont = {4, 0.62f}, kTextFont = {0, 0.44f}; // 4 is narrow

enum class Align { Left, Centre, Right };

constexpr float kPanelLeft = 20.0f, kPanelTop = 12.0f;
constexpr float kBorder = 2.0f, kPadding = 6.0f, kTextInset = 10.0f;
constexpr float kTitleHeight = 42.0f, kRule = 1.5f;
// Eighteen rows, the most any menu has, just fit on the screen.
constexpr float kRowHeight = 34.5f, kPageWidth = 360.0f, kLongListWidth = 430.0f;
constexpr float kHintGap = 12.0f, kHintWidth = 440.0f;
constexpr Box kMessageBox = {490.0f, 630.0f, 500.0f, 44.0f};

void draw_box(const Box &box, Colour colour)
{
	native::DRAW_RECT((box.left + box.width / 2) / kScreenWidth, (box.top + box.height / 2) / kScreenHeight,
	                    box.width / kScreenWidth, box.height / kScreenHeight,
	                    colour.r, colour.g, colour.b, colour.alpha);
}

// Level with the middle of the box
void draw_text(const std::string &text, const Box &box, Font font, Colour colour, Align align)
{
	float left = (box.left + kTextInset) / kScreenWidth;
	float right = (box.left + box.width - kTextInset) / kScreenWidth;
	float middle = (box.left + box.width / 2) / kScreenWidth;
	float textHeight = native::GET_RENDERED_CHARACTER_HEIGHT(font.scale, font.id);
	float top = (box.top + box.height / 2) / kScreenHeight - textHeight / 2;

	native::SET_TEXT_FONT(font.id);
	native::SET_TEXT_SCALE(0.0f, font.scale);
	native::SET_TEXT_COLOUR(colour.r, colour.g, colour.b, colour.alpha);
	native::SET_TEXT_CENTRE(align == Align::Centre);
	native::SET_TEXT_RIGHT_JUSTIFY(align == Align::Right);
	// Aligning to the right is done against the end of the wrapping area.
	native::SET_TEXT_WRAP(0.0f, align == Align::Right ? right : 1.0f);
	native::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 0);
	native::SET_TEXT_EDGE(0, 0, 0, 0, 0);
	native::BEGIN_TEXT_COMMAND_DISPLAY_TEXT("STRING");
	native::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(text.c_str());
	native::END_TEXT_COMMAND_DISPLAY_TEXT(align == Align::Centre ? middle : align == Align::Right ? right : left, top);
}

// Draws the background, border and title. Returns the space left for options.
Box draw_panel(const std::string &title, const std::string &note, float width, float height)
{
	Box content = {kPanelLeft + kBorder + kPadding, kPanelTop + kBorder + kTitleHeight + kRule + kPadding, width, height};
	Box inside = {kPanelLeft + kBorder, kPanelTop + kBorder, width + 2 * kPadding, kTitleHeight + kRule + height + 2 * kPadding};
	float outerWidth = inside.width + 2 * kBorder;

	draw_box(inside, kPanel);
	draw_box({kPanelLeft, kPanelTop, outerWidth, kBorder}, kLightBlue);
	draw_box({kPanelLeft, inside.top + inside.height, outerWidth, kBorder}, kLightBlue);
	draw_box({kPanelLeft, inside.top, kBorder, inside.height}, kLightBlue);
	draw_box({inside.left + inside.width, inside.top, kBorder, inside.height}, kLightBlue);

	Box heading = {content.left, inside.top, width, kTitleHeight};
	draw_text(title, heading, kTitleFont, kWhite, Align::Left);
	if (!note.empty()) draw_text(note, heading, kTitleFont, kLightBlue, Align::Right);
	draw_box({heading.left, heading.top + heading.height, width, kRule}, kLightBlue);
	return content;
}

} // namespace

void draw_page(const std::string &title, const std::string &note, const std::vector<Row> &rows, int active, bool longList)
{
	Box content = draw_panel(title, note, longList ? kLongListWidth : kPageWidth, rows.size() * kRowHeight);
	for (int i = 0; i < static_cast<int>(rows.size()); i++)
	{
		const bool highlighted = i == active;
		Box row = {content.left, content.top + i * kRowHeight, content.width, kRowHeight};
		if (highlighted) draw_box(row, kLightBlue);
		draw_text(rows[i].text, row, kTextFont, highlighted ? kBlack : kWhite, Align::Left);
		if (rows[i].value.empty()) continue;
		Colour on = highlighted ? kBlack : kLightBlue, off = highlighted ? kOffHighlighted : kOff;
		draw_text(rows[i].value, row, kTextFont, rows[i].faint ? off : on, Align::Right);
	}
}

void draw_hint(const std::string &text, bool longList)
{
	const float pageWidth = (longList ? kLongListWidth : kPageWidth) + 2 * (kPadding + kBorder);
	const Box box = {kPanelLeft + pageWidth + kHintGap, kPanelTop, kHintWidth, kTitleHeight + 2 * kBorder};
	draw_box(box, kPanel);
	draw_text(text, box, kTextFont, kLightBlue, Align::Centre);
}

void draw_message(const std::string &text)
{
	draw_box(kMessageBox, kPanel);
	draw_text(text, kMessageBox, kTextFont, kWhite, Align::Centre);
}
