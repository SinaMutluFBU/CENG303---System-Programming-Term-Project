// Integration tests against a real PostgreSQL server.
//
// They run only when SIS_TEST_DB_PASSWORD is set; otherwise they are skipped.
// Connection: SIS_TEST_DB_HOST / _PORT / _NAME / _USER / _PASSWORD.
// All data lives in the schema SIS_TEST_DB_SCHEMA (default "sis_test"), so
// the real "public.students" table is never touched.
#include <gtest/gtest.h>

#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>

#include "sis/cli.hpp"
#include "sis/errors.hpp"
#include "sis/pg_repository.hpp"

using namespace sis;

namespace {

class PgRepositoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (std::getenv("SIS_TEST_DB_PASSWORD") == nullptr) {
            GTEST_SKIP() << "SIS_TEST_DB_PASSWORD not set; skipping integration tests";
        }
        config_ = DbConfig::fromEnv("SIS_TEST_DB_");
        if (config_.schema.empty()) config_.schema = "sis_test";
        repo_ = std::make_unique<PgStudentRepository>(config_);
        repo_->ensureSchema();
        pqxx::work tx(repo_->connection());
        tx.exec("TRUNCATE students");
        tx.commit();
    }

    static Student student(int id, const std::string& email, const std::string& dept = "CSE") {
        return Student{id, "Ali", "Yılmaz", dept, email};
    }

    long countRows() {
        pqxx::read_transaction tx(repo_->connection());
        return tx.query_value<long>("SELECT count(*) FROM students");
    }

    DbConfig config_;
    std::unique_ptr<PgStudentRepository> repo_;
};

}  // namespace

TEST_F(PgRepositoryTest, AddThenFindReturnsSameRecord) {
    const Student s = student(1001, "ali@school.edu");
    repo_->add(s);
    const auto found = repo_->findById(1001);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(*found, s);
    EXPECT_FALSE(repo_->findById(9999).has_value());
}

TEST_F(PgRepositoryTest, ListIsOrderedAndCanFilterByDepartment) {
    repo_->add(student(3, "c@school.edu", "EE"));
    repo_->add(student(1, "a@school.edu", "CSE"));
    repo_->add(student(2, "b@school.edu", "CSE"));
    const auto all = repo_->list(std::nullopt);
    ASSERT_EQ(all.size(), 3u);
    EXPECT_EQ(all[0].id, 1);
    EXPECT_EQ(all[2].id, 3);
    EXPECT_EQ(repo_->list(std::string("EE")).size(), 1u);
}

TEST_F(PgRepositoryTest, DuplicateIdIsRejectedAsConflict) {
    repo_->add(student(1, "a@school.edu"));
    EXPECT_THROW(repo_->add(student(1, "other@school.edu")), ConflictError);
    EXPECT_EQ(countRows(), 1);
}

TEST_F(PgRepositoryTest, DuplicateEmailIsRejectedAsConflict) {
    repo_->add(student(1, "a@school.edu"));
    try {
        repo_->add(student(2, "a@school.edu"));
        FAIL() << "expected ConflictError";
    } catch (const ConflictError& e) {
        EXPECT_NE(std::string(e.what()).find("e-mail"), std::string::npos) << e.what();
    }
}

TEST_F(PgRepositoryTest, UpdateChangesOnlyGivenFields) {
    repo_->add(student(1, "a@school.edu"));
    StudentUpdate u;
    u.email = "new@school.edu";
    const Student updated = repo_->update(1, u);
    EXPECT_EQ(updated.email, "new@school.edu");
    EXPECT_EQ(updated.name, "Ali");
    EXPECT_EQ(repo_->findById(1)->email, "new@school.edu");
}

TEST_F(PgRepositoryTest, UpdateAndDeleteOfMissingStudentThrowNotFound) {
    StudentUpdate u;
    u.name = "X";
    EXPECT_THROW(repo_->update(42, u), NotFoundError);
    EXPECT_THROW(repo_->remove(42), NotFoundError);
}

TEST_F(PgRepositoryTest, FailedUpdateIsRolledBack) {
    repo_->add(student(1, "a@school.edu"));
    repo_->add(student(2, "b@school.edu"));
    StudentUpdate u;
    u.name = "Changed";
    u.email = "a@school.edu";  // collides with student 1
    EXPECT_THROW(repo_->update(2, u), ConflictError);
    const auto s2 = repo_->findById(2);
    EXPECT_EQ(s2->name, "Ali");  // name change was rolled back too
    EXPECT_EQ(s2->email, "b@school.edu");
}

TEST_F(PgRepositoryTest, DeleteRemovesRow) {
    repo_->add(student(1, "a@school.edu"));
    repo_->remove(1);
    EXPECT_EQ(countRows(), 0);
}

TEST_F(PgRepositoryTest, ImportCommitsAllRows) {
    std::ifstream csv(std::string(SIS_TEST_DATA_DIR) + "/students_valid.csv");
    ASSERT_TRUE(csv.good());
    repo_->addAll(parseStudentsCsv(csv));
    EXPECT_EQ(countRows(), 5);
}

TEST_F(PgRepositoryTest, ImportWithConflictRollsBackEverything) {
    repo_->add(student(1003, "existing@school.edu"));
    std::ifstream csv(std::string(SIS_TEST_DATA_DIR) + "/students_conflict.csv");
    ASSERT_TRUE(csv.good());
    const auto rows = parseStudentsCsv(csv);
    EXPECT_THROW(repo_->addAll(rows), ConflictError);
    EXPECT_EQ(countRows(), 1);  // only the pre-existing row remains
}

TEST_F(PgRepositoryTest, AppRunsFullCrudCycleAgainstDatabase) {
    std::ostringstream out;
    std::istringstream in;
    App app(*repo_, out, in);
    app.run(parseArgs({"add", "--id", "1001", "--name", "Ali", "--surname", "Yilmaz", "--dept", "CSE", "--email",
                       "ali@school.edu"}));
    app.run(parseArgs({"update", "--id", "1001", "--email", "ali.yilmaz@school.edu"}));
    app.run(parseArgs({"list"}));
    EXPECT_NE(out.str().find("ali.yilmaz@school.edu"), std::string::npos);
    app.run(parseArgs({"delete", "--id", "1001"}));
    EXPECT_EQ(countRows(), 0);
}

TEST_F(PgRepositoryTest, UnreachableServerGivesDatabaseError) {
    DbConfig bad = config_;
    bad.port = "1";  // nothing listens here
    bad.connectTimeoutSeconds = 2;
    EXPECT_THROW(PgStudentRepository{bad}, DatabaseError);
}
