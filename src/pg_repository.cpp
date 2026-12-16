#include "sis/pg_repository.hpp"

#include <string>
#include <utility>

#include "sis/errors.hpp"
#include "sis/logger.hpp"

namespace sis {
namespace {

// libpqxx 7.9 introduced exec(query, params) and deprecated exec_params();
// libpqxx 8 removed exec_params(). This keeps the code building on both
// Ubuntu 24.04 (7.8) and newer Homebrew versions.
template <typename... Args>
pqxx::result execParams(pqxx::transaction_base& tx, const std::string& sql, Args&&... args) {
#if PQXX_VERSION_MAJOR > 7 || (PQXX_VERSION_MAJOR == 7 && PQXX_VERSION_MINOR >= 9)
    return tx.exec(sql, pqxx::params{std::forward<Args>(args)...});
#else
    return tx.exec_params(sql, std::forward<Args>(args)...);
#endif
}

Student rowToStudent(const pqxx::row& r) {
    Student s;
    s.id = r["id"].as<int>();
    s.name = r["name"].as<std::string>();
    s.surname = r["surname"].as<std::string>();
    s.department = r["department"].as<std::string>();
    s.email = r["email"].as<std::string>();
    return s;
}

// Turns a unique-constraint violation into a message the user understands.
ConflictError conflictFrom(const pqxx::unique_violation& e, const std::string& context) {
    const std::string what = e.what();
    if (what.find("students_email_key") != std::string::npos) {
        return ConflictError(context + "this e-mail address is already registered.");
    }
    return ConflictError(context + "a student with this ID already exists.");
}

// Runs a database operation and converts libpqxx exceptions into SisError
// subclasses. SisErrors thrown by `fn` itself pass through unchanged.
template <typename Fn>
auto guarded(const std::string& operation, Fn&& fn) -> decltype(fn()) {
    try {
        return fn();
    } catch (const pqxx::unique_violation& e) {
        throw conflictFrom(e, "Cannot " + operation + ": ");
    } catch (const pqxx::broken_connection& e) {
        throw DatabaseError("Lost connection to the database during " + operation + ".");
    } catch (const pqxx::sql_error& e) {
        Logger::instance().error("SQL error during " + operation + ": " + e.what());
        throw DatabaseError("Database error during " + operation + ". See the log for details.");
    }
}

const char* kSelectColumns = "id, name, surname, department, email";

}  // namespace

PgStudentRepository::PgStudentRepository(const DbConfig& config) : schema_(config.schema) {
    try {
        conn_ = std::make_unique<pqxx::connection>(config.connectionString());
    } catch (const pqxx::broken_connection& e) {
        std::string reason = e.what();
        reason = reason.substr(0, reason.find('\n'));
        throw DatabaseError("Cannot connect to PostgreSQL at " + config.describe() + ": " + reason);
    }
    Logger::instance().debug("connected to " + config.describe());
}

void PgStudentRepository::ensureSchema() {
    guarded("create the schema", [&] {
        pqxx::work tx(*conn_);
        // Serialise concurrent first starts; released automatically at commit.
        tx.exec("SELECT pg_advisory_xact_lock(463001)");
        if (!schema_.empty()) {
            tx.exec("CREATE SCHEMA IF NOT EXISTS " + tx.quote_name(schema_));
        }
        tx.exec(
            "CREATE TABLE IF NOT EXISTS students ("
            "  id          INTEGER      PRIMARY KEY CHECK (id > 0),"
            "  name        VARCHAR(50)  NOT NULL,"
            "  surname     VARCHAR(50)  NOT NULL,"
            "  department  VARCHAR(10)  NOT NULL,"
            "  email       VARCHAR(254) NOT NULL,"
            "  created_at  TIMESTAMPTZ  NOT NULL DEFAULT now(),"
            "  updated_at  TIMESTAMPTZ  NOT NULL DEFAULT now(),"
            "  CONSTRAINT students_email_key UNIQUE (email)"
            ")");
        tx.commit();
    });
}

void PgStudentRepository::add(const Student& s) {
    guarded("add the student", [&] {
        pqxx::work tx(*conn_);
        execParams(tx,
                   "INSERT INTO students (id, name, surname, department, email) "
                   "VALUES ($1, $2, $3, $4, $5)",
                   s.id, s.name, s.surname, s.department, s.email);
        tx.commit();
    });
}

void PgStudentRepository::addAll(const std::vector<Student>& students) {
    guarded("import the students", [&] {
        pqxx::work tx(*conn_);
        for (std::size_t i = 0; i < students.size(); ++i) {
            const Student& s = students[i];
            try {
                execParams(tx,
                           "INSERT INTO students (id, name, surname, department, email) "
                           "VALUES ($1, $2, $3, $4, $5)",
                           s.id, s.name, s.surname, s.department, s.email);
            } catch (const pqxx::unique_violation& e) {
                // Leaving this scope without commit() rolls back every row.
                throw conflictFrom(e, "Import rolled back at record " + std::to_string(i + 1) +
                                          " (ID " + std::to_string(s.id) + "): ");
            }
        }
        tx.commit();
    });
}

std::optional<Student> PgStudentRepository::findById(int id) {
    return guarded("read the student", [&]() -> std::optional<Student> {
        pqxx::read_transaction tx(*conn_);
        const auto r = execParams(tx, std::string("SELECT ") + kSelectColumns + " FROM students WHERE id = $1", id);
        if (r.empty()) return std::nullopt;
        return rowToStudent(r[0]);
    });
}

std::vector<Student> PgStudentRepository::list(const std::optional<std::string>& department) {
    return guarded("list the students", [&] {
        pqxx::read_transaction tx(*conn_);
        // A NULL parameter disables the filter.
        const auto r = execParams(tx,
                                  std::string("SELECT ") + kSelectColumns +
                                      " FROM students WHERE ($1::text IS NULL OR department = $1) ORDER BY id",
                                  department);
        std::vector<Student> out;
        out.reserve(r.size());
        for (const auto& row : r) out.push_back(rowToStudent(row));
        return out;
    });
}

Student PgStudentRepository::update(int id, const StudentUpdate& c) {
    return guarded("update the student", [&] {
        pqxx::work tx(*conn_);
        // COALESCE keeps the current value for fields that were not given (NULL).
        const auto r = execParams(tx,
                                  "UPDATE students SET "
                                  "  name       = COALESCE($2, name),"
                                  "  surname    = COALESCE($3, surname),"
                                  "  department = COALESCE($4, department),"
                                  "  email      = COALESCE($5, email),"
                                  "  updated_at = now() "
                                  "WHERE id = $1 RETURNING " + std::string(kSelectColumns),
                                  id, c.name, c.surname, c.department, c.email);
        if (r.empty()) throw NotFoundError("No student with ID " + std::to_string(id) + ".");
        Student updated = rowToStudent(r[0]);
        tx.commit();
        return updated;
    });
}

void PgStudentRepository::remove(int id) {
    guarded("delete the student", [&] {
        pqxx::work tx(*conn_);
        const auto r = execParams(tx, "DELETE FROM students WHERE id = $1 RETURNING id", id);
        if (r.empty()) throw NotFoundError("No student with ID " + std::to_string(id) + ".");
        tx.commit();
    });
}

}  // namespace sis
