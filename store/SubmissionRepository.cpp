#include "store/SubmissionRepository.hpp"

#include <stdexcept>
#include <utility>

#include "common/Errors.hpp"
#include "common/JsonFile.hpp"
#include "common/ModelsJson.hpp"

namespace physbuild {

SubmissionRepository::SubmissionRepository(std::filesystem::path file) : file_(std::move(file)) {}

std::vector<Submission> SubmissionRepository::listAll() const {
    const auto records = files::loadArray(file_);
    std::vector<Submission> result;
    result.reserve(records.size());
    try {
        for (const auto& record : records) {
            result.push_back(record.get<Submission>());
        }
    } catch (const nlohmann::json::exception&) {
        throw StorageError("неверный формат записи в " + file_.string());
    } catch (const std::invalid_argument& error) {
        throw StorageError("неверный формат записи в " + file_.string() + ": " + error.what());
    }
    return result;
}

void SubmissionRepository::saveAll(const std::vector<Submission>& submissions) {
    nlohmann::json records = submissions;
    files::saveArray(file_, records);
}

}  // namespace physbuild
