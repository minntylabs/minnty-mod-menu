#include "repair_tests.h"

#include "check.h"

#include <atomic>
#include <fstream>
#include <iterator>
#include <string>

#include <windows.h>

namespace {

template <typename Function>
Function in_game(const char *name)
{
	return reinterpret_cast<Function>(GetProcAddress(GetModuleHandleA(nullptr), name));
}

// Stands in for Direct3D's fence, with its functions in the same places.
struct Fence
{
	using Any = void (*)();
	Any *functions = table;
	std::atomic<UINT64> reached{0};
	HRESULT answer = S_OK;

	static UINT64 completed(Fence *fence) { return fence->reached; }
	static HRESULT set_event(Fence *fence, UINT64, HANDLE) { return fence->answer; }
	static Any table[11];
};
Fence::Any Fence::table[11] = {
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	reinterpret_cast<Any>(&completed), reinterpret_cast<Any>(&set_event), nullptr,
};

// The game's wait, on a thread of its own in case it never ends.
struct Wait
{
	Fence fence;
	void *holder[3] = {nullptr, nullptr, &fence};
	HANDLE event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
	HANDLE thread = nullptr;

	void start()
	{
		thread = CreateThread(nullptr, 0, [](void *self) -> DWORD {
			auto *wait = static_cast<Wait *>(self);
			in_game<void (*)(void *, UINT64, void *)>("run_fence_wait")(wait->holder, 132, wait->event);
			return 0;
		}, this, 0, nullptr);
	}

	bool ends_within(DWORD time) const { return WaitForSingleObject(thread, time) == WAIT_OBJECT_0; }
};

int rescues_noted()
{
	std::ifstream file("MinntyModMenu.log");
	const std::string text{std::istreambuf_iterator<char>(file), {}};
	CHECK(text.find("Startup freeze repair: ready") != std::string::npos);
	int count = 0;
	for (size_t at = 0; (at = text.find("set going again", at)) != std::string::npos; at++) count++;
	return count;
}

} // namespace

void test_self_radio_rest()
{
	auto radio_loop = in_game<void (*)(void *)>("run_radio_loop");
	alignas(8) unsigned char stream[0x840] = {50};
	stream[0x831] = 1;
	const DWORD start = GetTickCount();
	radio_loop(stream);
	CHECK(GetTickCount() - start >= 40); // a rest each time round
	CHECK(stream[0] == 0 && stream[0x831] == 0); // and the game's own part still ran
}

// Waits that go wrong are left behind, as their threads may still be using them.
void test_startup_freeze()
{
	const int before = rescues_noted();

	auto &normal = *new Wait;
	normal.start();
	CHECK(!normal.ends_within(200));
	normal.fence.reached = 132;
	SetEvent(normal.event);
	CHECK(normal.ends_within(1000));
	CHECK(rescues_noted() == before);

	auto &missed = *new Wait; // the freeze: the event went to another thread
	missed.start();
	CHECK(!missed.ends_within(200));
	missed.fence.reached = 134;
	CHECK(missed.ends_within(1000));
	CHECK(rescues_noted() == before + 1);

	auto &early = *new Wait; // the event was meant for another thread
	early.fence.reached = 131;
	SetEvent(early.event);
	early.start();
	CHECK(!early.ends_within(200));
	early.fence.reached = 132;
	SetEvent(early.event);
	CHECK(early.ends_within(1000));

	auto &failing = *new Wait; // a lost graphics card is still dealt with by the game
	const int failures = in_game<int (*)()>("fence_failures")();
	failing.fence.answer = static_cast<HRESULT>(0x887A0005);
	failing.start();
	CHECK(!failing.ends_within(200));
	CHECK(in_game<int (*)()>("fence_failures")() == failures + 1);
	SetEvent(failing.event);
	CHECK(failing.ends_within(1000));
}
