#include "engine/core/log.hpp"

namespace {

LogWriter gWriter = nullptr;

} // namespace

void Log(const std::string &line) noexcept
{
    if (gWriter != nullptr)
        gWriter(line);
}

void SetLogWriter(LogWriter writer) noexcept
{
    gWriter = writer;
}
