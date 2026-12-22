#include "analyze/ReportRepository.hpp"

#include <stdexcept>
#include <utility>

#include "common/Errors.hpp"
#include "common/JsonFile.hpp"
#include "common/ModelsJson.hpp"

namespace physbuild {

ReportRepository::ReportRepository(std::filesystem::path file) : file_(std::move(file)) {}

void ReportRepository::add(const BuildReport& report) {
    auto records = files::loadArray(file_);
    records.push_back(report);
    files::saveArray(file_, records);
}

std::vector<BuildReport> ReportRepository::listByAssignment(
    const std::string& assignmentId) const {
    std::vector<BuildReport> result;
    try {
        for (const auto& record : files::loadArray(file_)) {
            if (record.at("assignment_id").get<std::string>() != assignmentId) {
                continue;
            }
            result.push_back(record.get<BuildReport>());
        }
    } catch (const nlohmann::json::exception&) {
        throw StorageError("неверный формат записи в " + file_.string());
    } catch (const std::invalid_argument& error) {
        throw StorageError("неверный формат записи в " + file_.string() + ": " + error.what());
    }
    
    return result;
}

}  // namespace physbuild
