#pragma once

#include <filesystem>
#include <string>

#include <nlohmann/json.hpp>

namespace physbuild::files {

std::string readFile(const std::filesystem::path& path);

void writeFileSafe(const std::filesystem::path& path, const std::string& content);

nlohmann::json loadArray(const std::filesystem::path& path);

void saveArray(const std::filesystem::path& path, const nlohmann::json& records);

}  // namespace physbuild::files
