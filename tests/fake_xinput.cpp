// A stand-in for XInput, with one controller whose buttons the tests hold down.
#include <windows.h>
#include <xinput.h>

static XINPUT_STATE pad;
static bool vibrated = false;

extern "C" {
DWORD WINAPI fake_get_state(DWORD index, XINPUT_STATE *state)
{
	if (index != 0) return ERROR_DEVICE_NOT_CONNECTED;
	*state = pad;
	return ERROR_SUCCESS;
}
DWORD WINAPI fake_set_state(DWORD, XINPUT_VIBRATION *)
{
	vibrated = true;
	return ERROR_SUCCESS;
}
void hold_buttons(WORD buttons)
{
	pad.Gamepad.wButtons = buttons;
	pad.Gamepad.sThumbLX = 1234;
	pad.dwPacketNumber++;
}
bool has_vibrated() { return vibrated; }
}
