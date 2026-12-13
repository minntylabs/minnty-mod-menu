#pragma once

#define CHECK(condition) check(condition, #condition, __FILE__, __LINE__)
void check(bool passed, const char *what, const char *file, int line);
