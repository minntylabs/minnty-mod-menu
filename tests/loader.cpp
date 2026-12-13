// Runs the tests, which live in the stand-in ScriptHookV.dll.
#include <windows.h>

int main()
{
	HMODULE dll = LoadLibraryA("ScriptHookV.dll");
	auto run = dll ? reinterpret_cast<int (*)()>(GetProcAddress(dll, "run_tests")) : nullptr;
	return run ? run() : 2;
}
