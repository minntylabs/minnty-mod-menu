// Runs the tests, which live in the stand-in ScriptHookV.dll.
#include <windows.h>
#include <xinput.h>

// A copy of the game's code that brings back adverts, for the menu to find. It is
// never run. Its last part sets a flag 4096 bytes on, also in here.
__attribute__((section(".text"), used)) unsigned char advertCode[8192] = {
	0x83, 0xBF, 0x54, 0x18, 0x00, 0x00, 0x05, 0x72, 0x15, 0xC6, 0x87, 0x35, 0x18, 0x00, 0x00, 0x01,
	0xC6, 0x05, 0x00, 0x10, 0x00, 0x00, 0x01, 0x31, 0xF6,
};

extern "C" __declspec(dllexport) unsigned char *advert_code()
{
	DWORD before; // the flag can be written to in the game
	VirtualProtect(advertCode, sizeof advertCode, PAGE_EXECUTE_READWRITE, &before);
	return advertCode;
}

// A copy of the game's loop that keeps a processor core busy, and something for it to
// call: it counts down at the start of what it is given, then says it isn't busy.
extern "C" void radio_loop(void *stream);
__asm__(R"(
	.text
	.p2align 4
	.globl radio_loop
radio_loop:
	push %rsi
	sub $32, %rsp
	mov %rcx, %rsi
1:	mov %rsi, %rcx
	call radio_update
	cmpb $0, 0x831(%rsi)
	jne 1b
	add $32, %rsp
	pop %rsi
	ret
radio_update:
	decl (%rcx)
	jnz 2f
	movb $0, 0x831(%rcx)
2:	ret
)");

extern "C" __declspec(dllexport) void run_radio_loop(void *stream)
{
	radio_loop(stream);
}

// The game's own use of the controller, which the menu steps into.
extern "C" __declspec(dllexport) DWORD read_controller(XINPUT_STATE *state)
{
	return XInputGetState(0, state);
}

extern "C" __declspec(dllexport) void vibrate_controller()
{
	XINPUT_VIBRATION strong = {65535, 65535};
	XInputSetState(0, &strong);
}

int main()
{
	HMODULE dll = LoadLibraryA("ScriptHookV.dll");
	auto run = dll ? reinterpret_cast<int (*)()>(GetProcAddress(dll, "run_tests")) : nullptr;
	return run ? run() : 2;
}
