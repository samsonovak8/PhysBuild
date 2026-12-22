#pragma once

#include <filesystem>

#include "analyze/IAnalysisService.hpp"
#include "analyze/ReportRepository.hpp"
#include "analyze/Rules.hpp"

namespace physbuild {

class AnalysisService : public IAnalysisService {
public:
    explicit AnalysisService(const std::filesystem::path& root,
                             RuleList rules = makeDefaultRules());

    BuildReport analyze(const AnalysisRequest& request) override;
    std::vector<BuildReport> listReportsByAssignment(const std::string& assignmentId) const override;

private:
    ReportRepository repository_;
    RuleList rules_;
};

}  // namespace physbuild
