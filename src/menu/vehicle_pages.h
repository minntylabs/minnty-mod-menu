// Choosing a vehicle: first its type, then its name.
#pragma once

#include "core/natives.h"
#include "menu/menu.h"

// `choose` is called from the second page, which stays open unless it leaves. Each
// vehicle can be previewed first, on a further page where `chooseLabel` chooses it.
Page vehicle_types_page(Menu &menu, const std::string &title, const std::string &chooseLabel, std::function<void(Hash)> choose);
