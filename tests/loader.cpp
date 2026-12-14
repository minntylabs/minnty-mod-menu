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

// A copy of the end of the game's function that waits for the graphics card. It is given
// something with a fence 16 bytes on, and the point to wait for.
extern "C" void fence_wait(void *holder, unsigned long long point);
extern "C" { void *fenceEvents[1]; int fenceFailures; void *fenceWaitFunction; }
__asm__(R"(
	.text
	.p2align 4
	.globl fence_wait
fence_wait:
	push %r14
	push %rsi
	push %rdi
	push %rbx
	sub $0x28, %rsp
	mov %rcx, %rdi
	mov %rdx, %rsi
	xor %edx, %edx
	.p2align 4
	mov 0x10(%rdi), %rcx
	lea fenceEvents(%rip), %rax
	mov (%rax,%rdx,8), %rdi
	mov (%rcx), %rax
	mov %rsi, %rdx
	mov %rdi, %r8
	call *0x48(%rax)
	test %eax, %eax
	jns 1f
	lea 0x7785fffb(%rax), %ecx
	cmp $0x1b, %ecx
	ja 1f
	mov $0x8000007, %edx
	bt %ecx, %edx
	jae 1f
	mov %eax, %ecx
	call fence_failed
1:	mov fenceWaitFunction(%rip), %rsi
	.byte 0x66, 0x66, 0x66, 0x66, 0x66, 0x2E, 0x0F, 0x1F, 0x84, 0, 0, 0, 0, 0
2:	mov %rdi, %rcx
	mov $0x32, %edx
	call *%rsi
	test %eax, %eax
	jne 2b
	add $0x28, %rsp
	pop %rbx
	pop %rdi
	pop %rsi
	pop %r14
	ret
fence_failed:
	incl fenceFailures(%rip)
	ret
)");

extern "C" __declspec(dllexport) void run_fence_wait(void *holder, unsigned long long point, void *event)
{
	fenceEvents[0] = event;
	fenceWaitFunction = reinterpret_cast<void *>(&WaitForSingleObject);
	fence_wait(holder, point);
}

extern "C" __declspec(dllexport) int fence_failures()
{
	return fenceFailures;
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
