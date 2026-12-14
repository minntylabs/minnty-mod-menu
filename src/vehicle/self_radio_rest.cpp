#include "vehicle/self_radio_rest.h"

#include "core/game_code.h"

#include <cstring>

#include <windows.h>

// While a track plays, the game's thread for Self Radio goes round this without a pause:
//
//     again: mov  rcx, rsi
//            call update                 ; returns at once if there is nothing to do
//            cmp  byte [rsi + busy], 0
//            jne  again
//
// The call is sent to a few instructions of our own instead, which call `update` and
// then, if it is still busy, sleep for a millisecond.

namespace {

constexpr int kAny = kAnyByte;
const std::vector<int> kBusyLoop = {
	0x48, 0x89, 0xF1,
	0xE8, kAny, kAny, kAny, kAny,
	0x80, 0xBE, 0x31, 0x08, 0x00, 0x00, 0x00,
	0x75, 0xEF,
};
constexpr int kCall = 3;

class Code
{
public:
	Code &add(std::initializer_list<uint8_t> more)
	{
		bytes.insert(bytes.end(), more);
		return *this;
	}

	Code &add_address(const void *address)
	{
		uint8_t parts[sizeof address];
		std::memcpy(parts, &address, sizeof address);
		bytes.insert(bytes.end(), parts, parts + sizeof parts);
		return *this;
	}

	const std::vector<uint8_t> &all() const { return bytes; }

private:
	std::vector<uint8_t> bytes;
};

std::vector<uint8_t> update_then_rest(const void *update)
{
	return Code()
		.add({0x53, 0x48, 0x83, 0xEC, 0x20})                   // push rbx; sub rsp, 32
		.add({0x48, 0x89, 0xCB})                               // mov rbx, rcx
		.add({0x48, 0xB8}).add_address(update)                 // mov rax, update
		.add({0xFF, 0xD0})                                     // call rax
		.add({0x80, 0xBB, 0x31, 0x08, 0x00, 0x00, 0x00})       // cmp byte [rbx + busy], 0
		.add({0x74, 0x11})                                     // je done
		.add({0xB9, 0x01, 0x00, 0x00, 0x00})                   // mov ecx, 1
		.add({0x48, 0xB8}).add_address(reinterpret_cast<const void *>(&Sleep)) // mov rax, Sleep
		.add({0xFF, 0xD0})                                     // call rax
		.add({0x48, 0x83, 0xC4, 0x20, 0x5B, 0xC3})             // done: add rsp, 32; pop rbx; ret
		.all();
}

} // namespace

// If a game update has moved the code, nothing is changed, which does no harm.
void let_self_radio_rest()
{
	uint8_t *loop = find_game_code(kBusyLoop);
	if (!loop) return;
	uint8_t *call = loop + kCall;
	if (uint8_t *replacement = add_code_near(call, update_then_rest(called_by(call)))) redirect_call(call, replacement);
}
