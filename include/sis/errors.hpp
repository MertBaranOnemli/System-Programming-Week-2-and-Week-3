#pragma once

#include <stdexcept>

namespace sis {

// Each error type maps to its own CLI exit code (see commands.hpp), so the
// caller - a person or a script - can tell WHY a command failed.

// Wrong command line syntax: unknown option, missing value, ...
struct UsageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Syntactically fine but invalid data: bad e-mail, negative id, ...
struct ValidationError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// The requested student does not exist.
struct NotFoundError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// The operation would break a uniqueness rule (duplicate id or e-mail).
struct ConflictError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

}  // namespace sis
