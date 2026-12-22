#pragma once

#include <string>
#include <vector>

#include "common/Models.hpp"

namespace physbuild {

class IFileStore {
public:
    virtual ~IFileStore() = default;

    virtual Submission save(const std::string& student,
                            const std::string& assignmentId,
                            const Artifact& artifact) = 0;

    virtual Artifact get(const std::string& submissionId) const = 0;

    virtual std::vector<Submission> listByAssignment(const std::string& assignmentId) const = 0;
};

}  // namespace physbuild
