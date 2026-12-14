// Notes for finding out later what happened, in MinntyModMenu.log.
#pragma once

#include <string>

// Adds a line, with the date and time. Can be called from any thread.
void write_log(const std::string &line);
