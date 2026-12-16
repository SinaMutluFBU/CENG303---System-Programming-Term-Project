#pragma once

#include <memory>
#include <pqxx/pqxx>

#include "sis/config.hpp"
#include "sis/repository.hpp"

namespace sis {

// PostgreSQL implementation using libpqxx.
// - Every query is parameterised ($1, $2, ...), so user input is never
//   concatenated into SQL (no SQL injection).
// - Every write runs inside a pqxx::work transaction. If anything throws
//   before commit(), the transaction is rolled back automatically when the
//   pqxx::work object is destroyed.
class PgStudentRepository : public StudentRepository {
public:
    // Opens the connection. Throws DatabaseError with a readable message.
    explicit PgStudentRepository(const DbConfig& config);

    // Creates the schema (if configured) and the students table if missing.
    void ensureSchema();

    void add(const Student& student) override;
    void addAll(const std::vector<Student>& students) override;
    std::optional<Student> findById(int id) override;
    std::vector<Student> list(const std::optional<std::string>& department) override;
    Student update(int id, const StudentUpdate& changes) override;
    void remove(int id) override;

    pqxx::connection& connection() { return *conn_; }

private:
    std::unique_ptr<pqxx::connection> conn_;
    std::string schema_;
};

}  // namespace sis
