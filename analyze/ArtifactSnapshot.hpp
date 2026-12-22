#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace physbuild {

struct ProjectFile {
    std::string path;
    std::uint64_t size = 0;
};

struct ArtifactSnapshot {
    bool readable = false;
    std::string problem;
    bool isArchive = false;
    std::vector<ProjectFile> files;
    std::vector<std::string> clutter;
    bool hasReadme = false;
};

}  // namespace physbuild
