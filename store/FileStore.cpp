#include "store/FileStore.hpp"

#include <system_error>
#include <utility>

#include "common/Errors.hpp"
#include "common/JsonFile.hpp"
#include "common/TextUtils.hpp"

namespace fs = std::filesystem;

namespace physbuild {
namespace {

bool isPlainFileName(const std::string& name) {
    return !name.empty() && name != "." && name != ".." && name.find('/') == std::string::npos && name.find('\0') == std::string::npos;
}

}  // namespace

FileStore::FileStore(fs::path root) : root_(std::move(root)), repository_(root_ / "submissions.json") {}

Submission FileStore::save(const std::string& student,
                           const std::string& assignmentId,
                           const Artifact& artifact) {
    if (!isPlainFileName(artifact.fileName)) {
        throw ValidationError("недопустимое имя файла");
    }
    auto existing = repository_.listAll();

    Submission submission;
    submission.id = std::to_string(existing.size() + 1);
    submission.student = student;
    submission.assignmentId = assignmentId;
    submission.submittedAt = text::currentTimestamp();
    submission.fileName = artifact.fileName;

    submission.attempt = 1;
    for (const auto& item : existing) {
        if (item.student == student && item.assignmentId == assignmentId) {
            ++submission.attempt;
        }
    }

    const fs::path directory = fs::path("artifacts") / submission.id;
    submission.artifactRef = (directory / artifact.fileName).generic_string();

    try {
        files::writeFileSafe(root_ / submission.artifactRef, artifact.content);
        existing.push_back(submission);
        repository_.saveAll(existing);
    } catch (...) {
        std::error_code ignored;
        fs::remove_all(root_ / directory, ignored);
        throw;
    }
    return submission;
}

Artifact FileStore::get(const std::string& submissionId) const {
    for (const auto& item : repository_.listAll()) {
        if (item.id == submissionId) {
            return {item.fileName, files::readFile(root_ / item.artifactRef)};
        }
    }
    throw NotFoundError("сдача " + submissionId + " не найдена");
}

std::vector<Submission> FileStore::listByAssignment(const std::string& assignmentId) const {
    std::vector<Submission> result;
    for (auto& item : repository_.listAll()) {
        if (item.assignmentId == assignmentId) {
            result.push_back(std::move(item));
        }
    }
    return result;
}

}  // namespace physbuild