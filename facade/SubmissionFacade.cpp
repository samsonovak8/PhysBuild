#include "facade/SubmissionFacade.hpp"

#include <algorithm>
#include <map>
#include <system_error>
#include <tuple>
#include <utility>

#include "common/Errors.hpp"
#include "common/JsonFile.hpp"
#include "common/TextUtils.hpp"

namespace fs = std::filesystem;

namespace physbuild {
namespace {

std::string requireName(const std::string& value, const std::string& field) {
    const std::string result = text::trim(value);
    if (result.empty()) {
        throw ValidationError("поле «" + field + "» не заполнено");
    }
    if (result.size() > SubmissionFacade::kMaxNameBytes) {
        throw ValidationError("поле «" + field + "» длиннее " +
                              std::to_string(SubmissionFacade::kMaxNameBytes) +
                              " байт");
    }
    return result;
}

Artifact loadArtifact(const fs::path& file) {
    std::error_code error;
    const auto status = fs::status(file, error);
    if (!fs::exists(status)) {
        throw FileNotFoundError("файл не найден: " + file.string());
    }
    if (!fs::is_regular_file(status)) {
        throw ValidationError("нужен файл, а не директория: " + file.string());
    }
    const auto size = fs::file_size(file, error);
    if (error) {
        throw ValidationError("не удалось прочитать файл: " + file.string());
    }
    if (size > SubmissionFacade::kMaxArtifactBytes) {
        throw ValidationError("файл больше 10 МБ");
    }
    const std::string name = file.filename().string();
    if (!text::isValidUtf8(name)) {
        throw ValidationError("имя файла должно быть в UTF-8");
    }
    try {
        return {name, files::readFile(file)};
    } catch (const StorageError&) {
        throw ValidationError("нет доступа на чтение файла: " + file.string());
    }
}

}  // namespace

SubmissionFacade::SubmissionFacade(IFileStore& store, IAnalysisService& analyzer)
    : store_(store), analyzer_(analyzer) {}

SubmitResult SubmissionFacade::submitWork(const std::string& student,
                                          const std::string& assignmentId,
                                          const fs::path& file) {
    const std::string name = requireName(student, "студент");
    const std::string assignment = requireName(assignmentId, "задание");
    Artifact artifact = loadArtifact(file);

    SubmitResult result;
    result.submission = store_.save(name, assignment, artifact);

    try {
        result.report = analyzer_.analyze(
            {result.submission.id, assignment, std::move(artifact)});
    } catch (const BaseError& error) {
        result.analysisError = error.what();
    }
    return result;
}

AssignmentSummary SubmissionFacade::getAssignmentSummary(const std::string& assignmentId) const {
    AssignmentSummary summary;
    summary.assignmentId = requireName(assignmentId, "задание");

    auto submissions = store_.listByAssignment(summary.assignmentId);

    std::map<std::string, BuildReport> reports;
    try {
        for (auto& report : analyzer_.listReportsByAssignment(summary.assignmentId)) {
            const std::string id = report.submissionId;
            reports[id] = std::move(report);
        }
    } catch (const BaseError& error) {
        summary.warning = error.what();
    }

    summary.rows.reserve(submissions.size());
    for (auto& submission : submissions) {
        SummaryRow row;
        row.submission = std::move(submission);
        const auto found = reports.find(row.submission.id);
        if (found != reports.end()) {
            row.report = std::move(found->second);
        }
        summary.rows.push_back(std::move(row));
    }

    std::sort(summary.rows.begin(), summary.rows.end(),
              [](const SummaryRow& a, const SummaryRow& b) {
                  return std::tie(a.submission.student, a.submission.attempt) <
                         std::tie(b.submission.student, b.submission.attempt);
              });

    for (std::size_t i = 0; i < summary.rows.size(); ++i) {
        SummaryRow& row = summary.rows[i];
        if (i + 1 == summary.rows.size() || summary.rows[i + 1].submission.student != row.submission.student) {
            row.latestAttempt = true;
        }

        if (!row.latestAttempt) {
            continue;
        }

        ++summary.students;
        if (!row.report) {
            ++summary.unchecked;
        } else if (row.report->success()) {
            ++summary.passed;
        } else {
            ++summary.failed;
        }
    }

    return summary;
}

}  // namespace physbuild
