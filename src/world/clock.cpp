#include "world/clock.h"

#include "core/natives.h"
#include "core/switches.h"
#include "core/while_on.h"
#include "menu/message.h"

#include <cstdio>

namespace {

WhileOn stopped;

void show_time()
{
	char text[16];
	snprintf(text, sizeof text, "%02d:%02d", native::GET_CLOCK_HOURS(), native::GET_CLOCK_MINUTES());
	show_message(text);
}

} // namespace

void go_forward_an_hour()
{
	// Added rather than set, so that going past midnight also changes the date
	native::ADD_TO_CLOCK_TIME(1, 0, 0);
	show_time();
}

void go_back_an_hour()
{
	native::SET_CLOCK_TIME((native::GET_CLOCK_HOURS() + 23) % 24, native::GET_CLOCK_MINUTES(), native::GET_CLOCK_SECONDS());
	show_time();
}

int go_to_next_six()
{
	constexpr int kHalfDay = 12 * 3600, kSix = 6 * 3600;
	int now = native::GET_CLOCK_HOURS() * 3600 + native::GET_CLOCK_MINUTES() * 60 + native::GET_CLOCK_SECONDS();
	int wait = kHalfDay - (now + kSix) % kHalfDay; // already six o'clock: the next one
	native::ADD_TO_CLOCK_TIME(wait / 3600, wait / 60 % 60, wait % 60);
	return (now + wait) / 3600 % 24;
}

void update_clock()
{
	stopped.update(switches::stopClock.on, [](bool on) { native::PAUSE_CLOCK(on); });
}
