#pragma once

#include <optional>
#include <string>
#include <vector>

#include "sis/student.hpp"

namespace sis {

// Storage abstraction. The CLI only talks to this interface, so unit tests can
// use an in-memory implementation and production uses PostgreSQL.
class StudentRepository {
public:
    virtual ~StudentRepository() = default;

    // Throws ConflictError if the ID or e-mail already exists.
    virtual void add(const Student& student) = 0;

    // Adds all students in ONE transaction: either every row is stored or none.
    virtual void addAll(const std::vector<Student>& students) = 0;

    virtual std::optional<Student> findById(int id) = 0;

    // All students ordered by ID; optionally only one department.
    virtual std::vector<Student> list(const std::optional<std::string>& department) = 0;

    // Returns the updated record. Throws NotFoundError / ConflictError.
    virtual Student update(int id, const StudentUpdate& changes) = 0;

    // Throws NotFoundError if the student does not exist.
    virtual void remove(int id) = 0;
};

}  // namespace sis
