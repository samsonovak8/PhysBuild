#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "analyze/IAnalysisService.hpp"
#include "common/Models.hpp"
#include "store/IFileStore.hpp"

namespace physbuild {

struct SubmitResult {
    Submission submission;
    std::optional<BuildReport> report;
    std::string analysisError;
};

struct SummaryRow {
    Submission submission;
    std::optional<BuildReport> report;
    bool latestAttempt = false;
};

struct AssignmentSummary {
    std::string assignmentId;
    std::vector<SummaryRow> rows;
    std::string warning;

    std::size_t students = 0;
    std::size_t passed = 0;
    std::size_t failed = 0;
    std::size_t unchecked = 0;
};

class SubmissionFacade {
public:
    static constexpr std::size_t kMaxArtifactBytes = 10 * 1024 * 1024;
    static constexpr std::size_t kMaxNameBytes = 100;

    SubmissionFacade(IFileStore& store, IAnalysisService& analyzer);

    SubmitResult submitWork(const std::string& student,
                            const std::string& assignmentId,
                            const std::filesystem::path& file);

    AssignmentSummary getAssignmentSummary(const std::string& assignmentId) const;

private:
    IFileStore& store_;
    IAnalysisService& analyzer_;
};

}  // namespace physbuild
