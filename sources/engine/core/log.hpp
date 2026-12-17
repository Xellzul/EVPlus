// log lines from engine code
#pragma once

#include <string>

/// where Log sends each line
using LogWriter = void (*)(const std::string &line) noexcept;

/// sends `line` to the writer; does nothing when there is none
void Log(const std::string &line) noexcept;
/// `writer` gets every later line; nullptr stops logging
void SetLogWriter(LogWriter writer) noexcept;
