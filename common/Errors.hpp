#pragma once

#include <stdexcept>

namespace physbuild {

struct BaseError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct ValidationError : BaseError {
    using BaseError::BaseError;
};

struct FileNotFoundError : BaseError {
    using BaseError::BaseError;
};

struct NotFoundError : BaseError {
    using BaseError::BaseError;
};

struct StorageError : BaseError {
    using BaseError::BaseError;
};

struct ServiceUnavailableError : BaseError {
    using BaseError::BaseError;
};

}  // namespace physbuild
