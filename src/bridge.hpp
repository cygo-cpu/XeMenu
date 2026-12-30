#pragma once
#include "version.hpp"
#include <windows.h>
namespace xe {
bool openLog(bool test);
void record(const char* fmt, ...);
bool registerLighting(const wchar_t* exe, bool verifiedCopy);
unsigned lightingStatus();
} // namespace xe
