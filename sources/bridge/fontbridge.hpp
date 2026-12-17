// FontLibrary for legacy code built without exceptions
#pragma once

#include <string>
#include <vector>
#include "engine/text/fontlibrary.hpp"

/// new FontLibrary, caller owns it; nullptr when the fallback family has no font, the reason in `why`
FontLibrary *MakeFontLibrary(std::vector<FontFile> files, const std::string &fallback, FontLibrary::Installed installed,
                             FontLibrary::LogSink log, std::string &why) noexcept;
