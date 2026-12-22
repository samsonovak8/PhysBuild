#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "common/Models.hpp"

namespace physbuild {

class ReportRepository {
public:
    explicit ReportRepository(std::filesystem::path file);

    void add(const BuildReport& report);

    std::vector<BuildReport> listByAssignment(const std::string& assignmentId) const;
private:
    std::filesystem::path file_;
};

}  // namespace physbuild
