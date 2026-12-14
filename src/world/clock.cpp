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

constexpr int kDay = 24 * 3600; // seconds

// Goes to the next time that is `time` or any number of `every` later, and returns
// it. If that is now, goes to the one after. All are in seconds since midnight.
int go_forward_to(int time, int every)
{
	const int now = native::GET_CLOCK_HOURS() * 3600 + native::GET_CLOCK_MINUTES() * 60 + native::GET_CLOCK_SECONDS();
	const int wait = every - (now - time + kDay) % every;
	native::ADD_TO_CLOCK_TIME(wait / 3600, wait / 60 % 60, wait % 60);
	return (now + wait) % kDay;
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
	return go_forward_to(6 * 3600, kDay / 2) / 3600;
}

void go_to_next(int hour)
{
	go_forward_to(hour * 3600, kDay);
}

void update_clock()
{
	stopped.update(active(switches::stopClock), [](bool on) { native::PAUSE_CLOCK(on); });
}
