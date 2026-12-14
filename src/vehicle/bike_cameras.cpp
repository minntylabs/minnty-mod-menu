#include "vehicle/bike_cameras.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <windows.h>

// The layout of the settings (the game calls them camCinematicMountedCameraMetadata),
// worked out from GTA V Enhanced 1.0.1158.16 by comparing cars' with motorbikes':
//
//     0x000  a pointer into the game's .exe
//     0x018  the same in all first-person vehicle views
//     0x04C  set only for motorbikes and quad bikes
//     0x14C  how far up it looks, in degrees: -6 to -12 for most motorbikes
//
// Anything that doesn't match all of these is left alone. Memory is read and written
// through Windows, which fails safely if the game has just given it up.

namespace {

constexpr size_t kViewKind = 0x18, kBikeKind = 0x4C, kPitch = 0x14C;
constexpr uint32_t kFirstPersonVehicle = 0xD2103606, kBike = 0xAE692AD4;
constexpr size_t kPartRead = kPitch + sizeof(float);
constexpr float kMostPitch = 45.0f; // the views themselves don't go much higher
constexpr size_t kAtOnce = 4 << 20;
constexpr uintptr_t kNearby = 16 << 20;

template <typename T>
T value_at(const uint8_t *at)
{
	T value;
	std::memcpy(&value, at, sizeof value);
	return value;
}

bool in_game_exe(uint64_t address)
{
	static const auto start = reinterpret_cast<uint64_t>(GetModuleHandleA(nullptr));
	static const auto size = reinterpret_cast<IMAGE_NT_HEADERS *>(
		start + reinterpret_cast<IMAGE_DOS_HEADER *>(start)->e_lfanew)->OptionalHeader.SizeOfImage;
	return address >= start && address < start + size;
}

bool is_bike_camera(const uint8_t *settings)
{
	if (value_at<uint32_t>(settings + kBikeKind) != kBike
		|| value_at<uint32_t>(settings + kViewKind) != kFirstPersonVehicle
		|| !in_game_exe(value_at<uint64_t>(settings))) return false;
	const float pitch = value_at<float>(settings + kPitch);
	return std::isfinite(pitch) && std::fabs(pitch) <= kMostPitch;
}

bool may_hold_settings(const MEMORY_BASIC_INFORMATION &region)
{
	return region.State == MEM_COMMIT && region.Type == MEM_PRIVATE && region.Protect == PAGE_READWRITE;
}

size_t read_memory(uintptr_t from, uint8_t *to, size_t size)
{
	SIZE_T count = 0;
	ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void *>(from), to, size, &count);
	return count;
}

} // namespace

void BikeCameras::start_search(bool lookEverywhere)
{
	buffer.resize(kAtOnce + kPartRead); // a little more, for any across the join
	next = 0;
	stopAt = UINTPTR_MAX;
	everywhere = lookEverywhere;
}

void BikeCameras::search_further()
{
	MEMORY_BASIC_INFORMATION region;
	while (next < stopAt && VirtualQuery(reinterpret_cast<void *>(next), &region, sizeof region))
	{
		const uintptr_t end = reinterpret_cast<uintptr_t>(region.BaseAddress) + region.RegionSize;
		if (!may_hold_settings(region))
		{
			next = end;
			continue;
		}
		const uintptr_t at = next;
		next = std::min<uintptr_t>(at + kAtOnce, end);
		look_in_buffer(at, read_memory(at, buffer.data(), std::min<uintptr_t>(buffer.size(), end - at)));
		return;
	}
	buffer = {}; // finished
}

void BikeCameras::look_in_buffer(uintptr_t address, size_t size)
{
	const auto own = reinterpret_cast<uintptr_t>(buffer.data());
	for (size_t i = 0; i < kAtOnce && i + kPartRead <= size; i += 8)
	{
		if (!is_bike_camera(&buffer[i])) continue;
		const uintptr_t settings = address + i;
		const bool ownCopy = settings >= own && settings < own + buffer.size();
		if (ownCopy || known(settings)) continue;
		cameras.push_back({settings, value_at<float>(&buffer[i + kPitch])});
		if (!everywhere) stopAt = std::min(stopAt, settings + kNearby);
	}
}

bool BikeCameras::known(uintptr_t settings) const
{
	return std::any_of(cameras.begin(), cameras.end(), [settings](const Camera &each) { return each.settings == settings; });
}

void BikeCameras::raise_by(float degrees)
{
	for (const Camera &camera : cameras)
	{
		uint8_t now[kPartRead];
		if (read_memory(camera.settings, now, sizeof now) != sizeof now || !is_bike_camera(now)) continue;
		const float pitch = std::clamp(camera.originalPitch + degrees, -kMostPitch, kMostPitch);
		WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void *>(camera.settings + kPitch), &pitch, sizeof pitch, nullptr);
	}
}
