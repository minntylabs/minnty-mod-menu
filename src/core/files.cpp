#include "core/files.h"

static std::string pathWithoutEnding;

void remember_module(HMODULE module)
{
	char path[MAX_PATH];
	std::string full(path, GetModuleFileNameA(module, path, MAX_PATH));
	pathWithoutEnding = full.substr(0, full.find_last_of('.'));
}

std::string file_beside_module(const char *ending)
{
	return pathWithoutEnding + ending;
}
