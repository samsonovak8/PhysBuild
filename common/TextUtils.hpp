#pragma once

#include <cstddef>
#include <string>

namespace physbuild::text {

std::string trim(const std::string& value);

std::string toLowerAscii(std::string value);

bool isValidUtf8(const std::string& value);

std::string currentTimestamp();

std::string baseName(const std::string& path);

}  // namespace physbuild::text
