#include "controller/game_volume.h"

#include <windows.h>

#include <audiopolicy.h>
#include <mmdeviceapi.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <string>

namespace {

constexpr int kNothingNew = -1;

std::atomic<int> wantedChange{0};
std::atomic<int> newlySet{kNothingNew};
HANDLE changeWanted = nullptr;

// Lets go of a COM object at the end of its scope.
template <typename T>
struct Held
{
	T *object = nullptr;
	Held() = default;
	Held(const Held &) = delete;
	Held &operator=(const Held &) = delete;
	~Held() { if (object) object->Release(); }
	T *operator->() const { return object; }
	void **to_fill() { return reinterpret_cast<void **>(&object); }
};

// Which group of sounds this is. It can only be found in the group's full name, as
// "...%b{1B2C3D4E-...}...". Windows would give the volume more directly, but Wine
// doesn't.
bool group_of(IAudioSessionControl2 &session, GUID &group)
{
	constexpr size_t kLength = 38; // with its braces
	LPWSTR name = nullptr;
	if (FAILED(session.GetSessionInstanceIdentifier(&name)) || !name) return false;
	const std::wstring full = name;
	CoTaskMemFree(name);
	const size_t mark = full.rfind(L"%b{");
	return mark != std::wstring::npos && SUCCEEDED(CLSIDFromString(full.substr(mark + 2, kLength).c_str(), &group));
}

using VolumeAction = std::function<void(ISimpleAudioVolume &)>;

void for_each_volume_on(IMMDevice &device, const VolumeAction &action)
{
	Held<IAudioSessionManager2> manager;
	if (FAILED(device.Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, manager.to_fill()))) return;

	// The sound that the game hasn't put in a group of its own
	Held<ISimpleAudioVolume> usual;
	if (SUCCEEDED(manager->GetSimpleAudioVolume(nullptr, 0, &usual.object))) action(*usual.object);

	Held<IAudioSessionEnumerator> sessions;
	int count = 0;
	if (FAILED(manager->GetSessionEnumerator(&sessions.object)) || FAILED(sessions->GetCount(&count))) return;
	for (int i = 0; i < count; i++)
	{
		Held<IAudioSessionControl> session;
		Held<IAudioSessionControl2> details;
		Held<ISimpleAudioVolume> volume;
		DWORD process = 0;
		GUID group;
		if (SUCCEEDED(sessions->GetSession(i, &session.object)) &&
		    SUCCEEDED(session->QueryInterface(__uuidof(IAudioSessionControl2), details.to_fill())) &&
		    SUCCEEDED(details->GetProcessId(&process)) && process == GetCurrentProcessId() &&
		    group_of(*details.object, group) &&
		    SUCCEEDED(manager->GetSimpleAudioVolume(&group, 0, &volume.object)))
			action(*volume.object);
	}
}

// Every volume that belongs to the game, on every device it could be playing on.
void for_each_game_volume(const VolumeAction &action)
{
	Held<IMMDeviceEnumerator> enumerator;
	Held<IMMDeviceCollection> devices;
	UINT count = 0;
	if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), enumerator.to_fill())) ||
	    FAILED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &devices.object)) ||
	    FAILED(devices->GetCount(&count))) return;
	for (UINT i = 0; i < count; i++)
	{
		Held<IMMDevice> device;
		if (SUCCEEDED(devices->Item(i, &device.object))) for_each_volume_on(*device.object, action);
	}
}

// Loudness as heard is far from proportional to the strength of the signal. The
// cube is what Linux desktops use, so a step here sounds like one there.
float strength_for(int percent)
{
	return std::pow(percent / 100.0f, 3.0f);
}

int percent_for(float strength)
{
	return static_cast<int>(std::lround(std::cbrt(strength) * 100));
}

DWORD WINAPI volume_thread(void *)
{
	if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 1;
	int percent = -1; // not yet known
	for (;;)
	{
		WaitForSingleObject(changeWanted, INFINITE);
		if (percent < 0)
			for_each_game_volume([&percent](ISimpleAudioVolume &volume) {
				float strength;
				if (SUCCEEDED(volume.GetMasterVolume(&strength))) percent = std::max(percent, percent_for(strength));
			});
		const int change = wantedChange.exchange(0);
		if (percent >= 0) percent = std::clamp(percent + change, 0, 100);
		bool set = false;
		if (percent >= 0)
			for_each_game_volume([percent, &set](ISimpleAudioVolume &volume) {
				if (SUCCEEDED(volume.SetMasterVolume(strength_for(percent), nullptr))) set = true;
			});
		newlySet = set ? percent : kVolumeFailed;
	}
}

} // namespace

void change_game_volume(int percent)
{
	if (!changeWanted)
	{
		changeWanted = CreateEventA(nullptr, FALSE, FALSE, nullptr);
		if (HANDLE thread = CreateThread(nullptr, 0, volume_thread, nullptr, 0, nullptr)) CloseHandle(thread);
	}
	wantedChange += percent;
	SetEvent(changeWanted);
}

int newly_set_volume()
{
	return newlySet.exchange(kNothingNew);
}
