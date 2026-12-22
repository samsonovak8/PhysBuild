#pragma once

#include <optional>
#include <string>
#include <vector>

namespace physbuild {

struct Artifact {
    std::string fileName;
    std::string content;
};

struct Submission {
    std::string id;
    std::string student;
    std::string assignmentId;
    std::string submittedAt;
    std::string fileName;
    std::string artifactRef;
    int attempt = 1;
};

enum class CheckLevel { Passed, Warning, Failed };

struct CheckResult {
    std::string name;
    CheckLevel level = CheckLevel::Passed;
    std::string details;
};

enum class BuildStatus { Passed, PassedWithWarnings, Failed };

struct BuildReport {
    std::string submissionId;
    std::string assignmentId;
    std::string createdAt;
    BuildStatus status = BuildStatus::Failed;
    std::vector<CheckResult> checks;

    bool success() const { return status != BuildStatus::Failed; }
};

struct AnalysisRequest {
    std::string submissionId;
    std::string assignmentId;
    Artifact artifact;
};

}  // namespace physbuild
