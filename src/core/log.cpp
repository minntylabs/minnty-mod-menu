#include "core/log.h"

#include "core/files.h"

void write_log(const std::string &line)
{
	SYSTEMTIME now;
	GetLocalTime(&now);
	char time[32];
	wsprintfA(time, "%04d-%02d-%02d %02d:%02d:%02d  ", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
	const std::string text = time + line + "\r\n";

	HANDLE file = CreateFileA(file_beside_module(".log").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) return;
	DWORD written;
	WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
	CloseHandle(file);
}
