// debug log for engine code
#pragma once

#include <cstdio>
#include <string_view>

/// closes any earlier file, then writes to `file` until EndLog closes it; nullptr = no log
void StartLog(std::FILE *file) noexcept;
/// closes the file; later calls write nothing
void EndLog() noexcept;
/// true while a file is set
bool LogIsOpen() noexcept;
/// writes `line` and a newline; no-op when closed
void Log(std::string_view line) noexcept;
