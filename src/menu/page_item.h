// An item that leads to a further page.
#pragma once

#include "menu/menu.h"

// `makePage` is only called when the item is chosen.
template <typename MakePage>
Item page_item(Menu &menu, const std::string &label, MakePage makePage)
{
	return {label, [&menu, makePage] { menu.enter(makePage()); }};
}
