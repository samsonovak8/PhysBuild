#pragma once

#include <filesystem>

#include "store/IFileStore.hpp"
#include "store/SubmissionRepository.hpp"

namespace physbuild {

class FileStore : public IFileStore {
public:
    explicit FileStore(std::filesystem::path root);

    Submission save(const std::string& student,
                    const std::string& assignmentId,
                    const Artifact& artifact) override;
    Artifact get(const std::string& submissionId) const override;
    std::vector<Submission> listByAssignment(const std::string& assignmentId) const override;

private:
    std::filesystem::path root_;
    SubmissionRepository repository_;
};

}  // namespace physbuild
