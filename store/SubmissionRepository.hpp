#pragma once

#include <filesystem>
#include <vector>

#include "common/Models.hpp"

namespace physbuild {

class SubmissionRepository {
public:
    explicit SubmissionRepository(std::filesystem::path file);

    std::vector<Submission> listAll() const;
    void saveAll(const std::vector<Submission>& submissions);

private:
    std::filesystem::path file_;
};

}  // namespace physbuild
