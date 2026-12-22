#pragma once

#include <cstddef>
#include <cstdint>

#include "analyze/ArtifactSnapshot.hpp"
#include "common/Models.hpp"

namespace physbuild {

ArtifactSnapshot inspectArtifact(const Artifact& artifact);

bool isSourceFile(const std::string& path);

}  // namespace physbuild
