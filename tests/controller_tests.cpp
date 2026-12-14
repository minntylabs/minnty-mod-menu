#include "controller_tests.h"

#include "check.h"
#include "fake_game.h"

#include <audioclient.h>
#include <audiopolicy.h>
#include <mmdeviceapi.h>
#include <xinput.h>

#include <cmath>
#include <cstdio>

using namespace fake;

namespace {

constexpr WORD kStart = XINPUT_GAMEPAD_START, kBack = XINPUT_GAMEPAD_BACK;
constexpr WORD kA = XINPUT_GAMEPAD_A, kB = XINPUT_GAMEPAD_B, kX = XINPUT_GAMEPAD_X;
constexpr WORD kUp = XINPUT_GAMEPAD_DPAD_UP, kDown = XINPUT_GAMEPAD_DPAD_DOWN, kRight = XINPUT_GAMEPAD_DPAD_RIGHT;

template <typename Function>
Function from(const char *module, const char *name)
{
	return reinterpret_cast<Function>(GetProcAddress(GetModuleHandleA(module), name));
}

// Reads the controller as the game does.
XINPUT_STATE game_reads()
{
	static auto read = from<DWORD (*)(XINPUT_STATE *)>(nullptr, "read_controller");
	XINPUT_STATE state = {};
	read(&state);
	return state;
}

// Holds these buttons and no others. Returns the ones that the game sees.
WORD hold(WORD buttons)
{
	static auto hold_buttons = from<void (*)(WORD)>("XINPUT1_4.dll", "hold_buttons");
	hold_buttons(buttons);
	const WORD seen = game_reads().Gamepad.wButtons;
	frames(1);
	return seen;
}

// Returns what the game saw at any point.
WORD tap(WORD button)
{
	const WORD seen = hold(button);
	return seen | hold(0);
}

WORD start_and(WORD button)
{
	WORD seen = hold(kStart);
	seen |= hold(kStart | button);
	seen |= hold(kStart);
	return seen | hold(0);
}

bool menu_open()
{
	frames(1);
	return !screen.empty();
}

} // namespace

void test_controller()
{
	Sleep(2600); // until no message is showing
	CHECK(!menu_open());

	// Closed: everything is the game's, and Start reaches it when let go
	CHECK(hold(kA | kUp) == (kA | kUp));
	CHECK(hold(0) == 0 && game_reads().Gamepad.sThumbLX == 1234);
	CHECK(hold(kStart) == 0);
	CHECK(hold(0) == kStart);
	const DWORD packet = game_reads().dwPacketNumber;
	Sleep(120);
	CHECK(game_reads().Gamepad.wButtons == 0 && game_reads().dwPacketNumber != packet);

	// Open: the buttons are the menu's, and the sticks still the game's
	CHECK(start_and(kBack) == 0);
	CHECK(shows("MINNTY MOD MENU"));
	CHECK(tap(kDown) == 0 && tap(kA) == 0);
	frames(1);
	CHECK(shows("NEVER WANTED"));
	CHECK(tap(kX) == 0 && tap(kStart) == 0);
	CHECK(game_reads().Gamepad.sThumbLX == 1234);

	// Start and A is the preview button, not A: here there is nothing to preview
	CHECK(start_and(kA) == 0);
	frames(1);
	CHECK(shows("NEVER WANTED") && world.stars == 0);

	// B goes back, then closes, and only then is the game's again
	CHECK(hold(kB) == 0 && hold(0) == 0);
	CHECK(shows("MINNTY MOD MENU"));
	CHECK(hold(kB) == 0);
	CHECK(!menu_open());
	CHECK(hold(kB) == 0); // still held from closing it
	CHECK(hold(0) == 0 && tap(kB) == kB);

	// Start and Back close it from a further page too
	start_and(kBack);
	tap(kDown);
	tap(kA);
	CHECK(start_and(kBack) == 0);
	CHECK(!menu_open());

	// While the game is paused, its own menus need the buttons
	start_and(kBack);
	CHECK(menu_open());
	Sleep(600);
	CHECK(hold(kA) == kA && hold(0) == 0);
	CHECK(menu_open());
	press(VK_F9);

	CHECK(start_and(kRight) == 0);
	frames(1);
	CHECK(shows("only Self Radio can skip tracks"));

	// Vibration is left alone
	from<void (*)()>(nullptr, "vibrate_controller")();
	CHECK(from<bool (*)()>("XINPUT1_4.dll", "has_vibrated")());
}

// Plays silence, in a sound group of the kind given, to see what happens to its volume.
void test_volume_of(const GUID *group)
{
	IMMDeviceEnumerator *enumerator = nullptr;
	IMMDevice *device = nullptr;
	IAudioClient *client = nullptr;
	ISimpleAudioVolume *volume = nullptr;
	WAVEFORMATEX *format = nullptr;
	if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&enumerator))) ||
	    FAILED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device)) ||
	    FAILED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void **>(&client))) ||
	    FAILED(client->GetMixFormat(&format)) ||
	    FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, format, group)) ||
	    FAILED(client->GetService(__uuidof(ISimpleAudioVolume), reinterpret_cast<void **>(&volume))))
	{
		printf("volume not tested: no sound device here\n");
		return;
	}
	client->Start();
	float before = 0, after = 0;
	volume->GetMasterVolume(&before);
	start_and(kDown);
	for (int i = 0; i < 50; i++) // the first change has to find the sound devices
	{
		volume->GetMasterVolume(&after);
		if (after < before) break;
		Sleep(100);
	}
	Sleep(300);
	CHECK(after < before && after > 0);
	frames(1);
	bool told = false;
	for (const std::string &text : screen) told |= text.rfind("game volume ", 0) == 0;
	CHECK(told);

	// Held, it goes on changing
	hold(kStart | kUp);
	for (int i = 0; i < 20; i++)
	{
		Sleep(50);
		game_reads();
	}
	hold(0);
	Sleep(300);
	volume->GetMasterVolume(&after);
	CHECK(std::fabs(after - 1) < 0.001f);
	client->Stop();
	volume->Release();
	client->Release();
	CoTaskMemFree(format);
}

void test_controller_volume()
{
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	const GUID own = {0x1b2c3d4e, 0x1111, 0x2222, {1, 2, 3, 4, 5, 6, 7, 8}};
	test_volume_of(nullptr);
	test_volume_of(&own);
}
