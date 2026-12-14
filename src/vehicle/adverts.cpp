#include "vehicle/adverts.h"

#include "core/game_code.h"
#include "core/switches.h"
#include "menu/message.h"

#include <cstring>

// In its Sequential and Random modes, Self Radio should play only the player's
// music. But after failing five times in a row to start a song, the game sets a
// flag that brings back adverts, and stops tracks being skipped, until a song has
// played. This makes it keep trying songs instead. The code that does it:
//
//     cmp dword [rdi + failures], 5
//     jb  carry_on                    ; changed to jmp
//     mov byte [rdi + ...], 1
//     mov byte [rip + flag], 1
//     xor esi, esi                    ; the next track is an advert
//
// SET_RADIO_STATION_MUSIC_ONLY was tried first, and has no effect on Self Radio.

namespace {

constexpr int kAny = kAnyByte;
const std::vector<int> kFallBackToAdverts = {
	0x83, 0xBF, kAny, kAny, 0x00, 0x00, 0x05,
	0x72, 0x15,
	0xC6, 0x87, kAny, kAny, 0x00, 0x00, 0x01,
	0xC6, 0x05, kAny, kAny, kAny, kAny, 0x01,
	0x31, 0xF6,
};
constexpr int kJump = 7, kFlagOffset = 18, kAfterFlagIsSet = 23;
constexpr uint8_t kJumpIfFewer = 0x72, kJumpAlways = 0xEB;

bool searched = false;
bool skipping = false;
uint8_t *code = nullptr;

void clear_flag()
{
	int32_t offset;
	std::memcpy(&offset, code + kFlagOffset, sizeof offset);
	*static_cast<volatile uint8_t *>(code + kAfterFlagIsSet + offset) = 0;
}

} // namespace

void update_adverts()
{
	if (active(switches::skipAdverts) == skipping) return;
	skipping = active(switches::skipAdverts);
	if (!searched)
	{
		searched = true;
		code = find_game_code(kFallBackToAdverts);
	}
	if (!code || !change_game_code(code + kJump, skipping ? kJumpAlways : kJumpIfFewer))
	{
		if (skipping) show_message("can't skip adverts in this game version");
		return;
	}
	if (skipping) clear_flag();
}
