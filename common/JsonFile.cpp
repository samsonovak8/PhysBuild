#include "common/JsonFile.hpp"

#include <fstream>
#include <iterator>
#include <system_error>

#include "common/Errors.hpp"

namespace fs = std::filesystem;

namespace physbuild::files {

std::string readFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw StorageError("не удалось открыть файл " + path.string());
    }
    std::string content((std::istreambuf_iterator<char>(input)),
                        std::istreambuf_iterator<char>());
    if (input.bad()) {
        throw StorageError("ошибка чтения файла " + path.string());
    }
    return content;
}

void writeFileSafe(const fs::path& path, const std::string& content) {
    std::error_code error;
    if (path.has_parent_path()) {
        fs::create_directories(path.parent_path(), error);
        if (error) {
            throw StorageError("не удалось создать директорию " + path.parent_path().string() +
                               ": " + error.message());
        }
    }

    fs::path temporary = path;
    temporary += ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary);
        output.write(content.data(), static_cast<std::streamsize>(content.size()));
        output.close();
        if (!output) {
            fs::remove(temporary, error);
            throw StorageError("не удалось записать файл " + path.string());
        }
    }
    fs::rename(temporary, path, error);
    if (error) {
        const std::string reason = error.message();
        fs::remove(temporary, error);
        throw StorageError("не удалось сохранить файл " + path.string() + ": " + reason);
    }
}

nlohmann::json loadArray(const fs::path& path) {
    std::error_code error;
    if (!fs::exists(path, error)) {
        if (error) {
            throw StorageError("нет доступа к " + path.string() + ": " + error.message());
        }
        return nlohmann::json::array();
    }

    const auto records = nlohmann::json::parse(readFile(path), nullptr, false);
    if (!records.is_array()) {
        throw StorageError("повреждён файл данных " + path.string());
    }
    return records;
}

void saveArray(const fs::path& path, const nlohmann::json& records) {
    writeFileSafe(path, records.dump(2));
}

}  // namespace physbuild::files
