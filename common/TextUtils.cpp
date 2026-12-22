#include "common/TextUtils.hpp"

#include <algorithm>
#include <ctime>
#include <nlohmann/json.hpp>

namespace physbuild::text {

std::string trim(const std::string& value) {
    const char* spaces = " \t\r\n\f\v";
    const auto first = value.find_first_not_of(spaces);
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(spaces);
    return value.substr(first, last - first + 1);
}

std::string toLowerAscii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](char c) {
        return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    });
    return value;
}

bool isValidUtf8(const std::string& value) {
    try {
        (void)nlohmann::json(value).dump();
        return true;
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

std::string currentTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local);
    return buffer;
}

std::string baseName(const std::string& path) {
    const auto slash = path.find_last_of('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

}  // namespace physbuild::text
