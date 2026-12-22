#pragma once

#include <string>
#include <vector>

#include "common/Models.hpp"

namespace physbuild {

class IAnalysisService {
public:
    virtual ~IAnalysisService() = default;

    virtual BuildReport analyze(const AnalysisRequest& request) = 0;

    virtual std::vector<BuildReport> listReportsByAssignment(const std::string& assignmentId) const = 0;
};

}  // namespace physbuild
