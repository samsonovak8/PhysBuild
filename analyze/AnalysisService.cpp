#include "analyze/AnalysisService.hpp"

#include <utility>

#include "analyze/ArtifactInspector.hpp"
#include "common/TextUtils.hpp"

namespace physbuild {
namespace {

BuildStatus summarize(const std::vector<CheckResult>& checks) {
    BuildStatus status = BuildStatus::Passed;
    for (const auto& check : checks) {
        if (check.level == CheckLevel::Failed) {
            return BuildStatus::Failed;
        }
        if (check.level == CheckLevel::Warning) {
            status = BuildStatus::PassedWithWarnings;
        }
    }
    return status;
}

}  // namespace

AnalysisService::AnalysisService(const std::filesystem::path& root, RuleList rules)
    : repository_(root / "reports.json"), rules_(std::move(rules)) {}

BuildReport AnalysisService::analyze(const AnalysisRequest& request) {
    const ArtifactSnapshot project = inspectArtifact(request.artifact);

    BuildReport report;
    report.submissionId = request.submissionId;
    report.assignmentId = request.assignmentId;
    report.createdAt = text::currentTimestamp();

    if (!project.readable) {
        report.checks.push_back({"Артефакт читается", CheckLevel::Failed, project.problem});
    } else {
        report.checks.push_back({"Артефакт читается", CheckLevel::Passed,
                                 project.isArchive ? "ZIP-архив" : "одиночный файл"});
        for (const auto& rule : rules_) {
            if (rule->appliesTo(project)) {
                report.checks.push_back(rule->check(project));
            }
        }
    }
    report.status = summarize(report.checks);

    repository_.add(report);
    return report;
}

std::vector<BuildReport> AnalysisService::listReportsByAssignment(const std::string& assignmentId) const {
    return repository_.listByAssignment(assignmentId);
}

}  // namespace physbuild
