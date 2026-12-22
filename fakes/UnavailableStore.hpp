#pragma once

#include "common/Errors.hpp"
#include "store/IFileStore.hpp"

namespace physbuild {

class UnavailableStore : public IFileStore {
public:
    Submission save(const std::string&, const std::string&, const Artifact&) override {
        fail();
    }
    Artifact get(const std::string&) const override { fail(); }
    std::vector<Submission> listByAssignment(const std::string&) const override { fail(); }

private:
    [[noreturn]] static void fail() {
        throw ServiceUnavailableError("сервис хранения файлов недоступен");
    }
};

}  // namespace physbuild
