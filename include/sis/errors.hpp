#pragma once

#include <stdexcept>
#include <string>

namespace sis {

// Process exit codes. Documented in MANUAL.md.
enum class ExitCode : int {
    Ok = 0,
    Unexpected = 1,
    Usage = 2,        // bad command line or invalid input
    NotFound = 3,     // student does not exist
    Conflict = 4,     // duplicate ID or e-mail
    Database = 5,     // connection or query failure
};

// Base class for all errors the application reports to the user.
class SisError : public std::runtime_error {
public:
    SisError(ExitCode code, const std::string& message)
        : std::runtime_error(message), code_(code) {}
    ExitCode code() const noexcept { return code_; }

private:
    ExitCode code_;
};

class UsageError : public SisError {
public:
    explicit UsageError(const std::string& m) : SisError(ExitCode::Usage, m) {}
};

class ValidationError : public SisError {
public:
    explicit ValidationError(const std::string& m) : SisError(ExitCode::Usage, m) {}
};

class NotFoundError : public SisError {
public:
    explicit NotFoundError(const std::string& m) : SisError(ExitCode::NotFound, m) {}
};

class ConflictError : public SisError {
public:
    explicit ConflictError(const std::string& m) : SisError(ExitCode::Conflict, m) {}
};

class DatabaseError : public SisError {
public:
    explicit DatabaseError(const std::string& m) : SisError(ExitCode::Database, m) {}
};

}  // namespace sis
