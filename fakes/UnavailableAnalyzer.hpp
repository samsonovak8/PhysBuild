#pragma once

#include "analyze/IAnalysisService.hpp"
#include "common/Errors.hpp"

namespace physbuild {

class UnavailableAnalyzer : public IAnalysisService {
public:
    BuildReport analyze(const AnalysisRequest&) override { fail(); }
    std::vector<BuildReport> listReportsByAssignment(const std::string&) const override {
        fail();
    }

private:
    [[noreturn]] static void fail() {
        throw ServiceUnavailableError("сервис анализа недоступен");
    }
};

}  // namespace physbuild
