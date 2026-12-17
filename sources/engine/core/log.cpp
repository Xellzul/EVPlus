#include "engine/core/log.hpp"

namespace {

std::FILE *gFile = nullptr;

} // namespace

void StartLog(std::FILE *file) noexcept
{
    EndLog();
    gFile = file;
}

void EndLog() noexcept
{
    if (gFile != nullptr) {
        std::fclose(gFile);
        gFile = nullptr;
    }
}

bool LogIsOpen() noexcept
{
    return gFile != nullptr;
}

void LogText(std::string_view text) noexcept
{
    if (gFile == nullptr)
        return;
    std::fwrite(text.data(), 1, text.size(), gFile);
    std::fflush(gFile);
}

void Log(std::string_view line) noexcept
{
    if (gFile == nullptr)
        return;
    std::fwrite(line.data(), 1, line.size(), gFile);
    std::fputc('\n', gFile);
    std::fflush(gFile);
}
