#include "laser/laser_sound.h"

#include "core/levels.h"
#include "laser/laser_synth.h"

#include <windows.h>

#include <mmsystem.h>

#include <atomic>
#include <cstdint>

namespace {

constexpr int kChannels = 2;
constexpr int kBlocks = 4, kBlockLength = LaserSynth::kSampleRate / 80; // 12.5 ms each
constexpr ULONGLONG kStopAfter = 120; // ms without a call, longer than a slow frame
constexpr ULONGLONG kSampleLasts = 600;
constexpr DWORD kStuckAfter = 1000;   // ms, as when the sound device has gone

std::atomic<ULONGLONG> soundUntil{0};
std::atomic<float> volume{1.0f};
HANDLE wake = nullptr;

struct Block
{
	WAVEHDR header = {};
	std::int16_t samples[kBlockLength * kChannels];
};

void fill(Block &block, LaserSynth &synth)
{
	const bool firing = GetTickCount64() < soundUntil;
	const float strength = volume * 32767.0f;
	for (int i = 0; i < kBlockLength; i++)
	{
		const auto sample = static_cast<std::int16_t>(synth.next(firing) * strength);
		for (int channel = 0; channel < kChannels; channel++) block.samples[i * kChannels + channel] = sample;
	}
}

// Returns once the sound has faded away. Opened afresh each time, to follow
// changes of sound device.
void play()
{
	WAVEFORMATEX format = {};
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = kChannels;
	format.nSamplesPerSec = LaserSynth::kSampleRate;
	format.wBitsPerSample = 16;
	format.nBlockAlign = kChannels * sizeof(std::int16_t);
	format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

	HANDLE blockDone = CreateEventA(nullptr, FALSE, FALSE, nullptr);
	HWAVEOUT device = nullptr;
	if (waveOutOpen(&device, WAVE_MAPPER, &format, reinterpret_cast<DWORD_PTR>(blockDone), 0, CALLBACK_EVENT) == MMSYSERR_NOERROR)
	{
		static Block blocks[kBlocks]; // only this thread uses them
		LaserSynth synth;
		for (Block &block : blocks)
		{
			block.header = {};
			block.header.lpData = reinterpret_cast<LPSTR>(block.samples);
			block.header.dwBufferLength = sizeof block.samples;
			waveOutPrepareHeader(device, &block.header, sizeof block.header);
			fill(block, synth);
			waveOutWrite(device, &block.header, sizeof block.header);
		}
		int playing = kBlocks;
		for (int i = 0; playing > 0; i = (i + 1) % kBlocks)
		{
			WAVEHDR &header = blocks[i].header;
			bool stuck = false;
			while (!(header.dwFlags & WHDR_DONE) && !stuck)
				stuck = WaitForSingleObject(blockDone, kStuckAfter) == WAIT_TIMEOUT;
			if (stuck) break;
			if (synth.silent())
			{
				playing--; // let the rest play out
				continue;
			}
			fill(blocks[i], synth);
			if (waveOutWrite(device, &header, sizeof header) != MMSYSERR_NOERROR) break;
		}
		waveOutReset(device);
		for (Block &block : blocks) waveOutUnprepareHeader(device, &block.header, sizeof block.header);
		waveOutClose(device);
	}
	CloseHandle(blockDone);
}

DWORD WINAPI sound_thread(void *)
{
	for (;;)
	{
		WaitForSingleObject(wake, INFINITE);
		if (GetTickCount64() < soundUntil) play();
	}
}

} // namespace

static void sound_for(ULONGLONG milliseconds)
{
	volume = levels::laserVolume.percent / 100.0f;
	soundUntil = GetTickCount64() + milliseconds;
	if (!wake)
	{
		wake = CreateEventA(nullptr, FALSE, FALSE, nullptr);
		if (HANDLE thread = CreateThread(nullptr, 0, sound_thread, nullptr, 0, nullptr)) CloseHandle(thread);
	}
	SetEvent(wake);
}

void keep_laser_sounding()
{
	sound_for(kStopAfter);
}

void sample_laser_sound()
{
	sound_for(kSampleLasts);
}
