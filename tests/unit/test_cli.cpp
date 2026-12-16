#include <gtest/gtest.h>

#include <map>
#include <sstream>

#include "sis/cli.hpp"
#include "sis/errors.hpp"

using namespace sis;

namespace {

// In-memory repository so CLI behaviour can be tested without a database.
// Mirrors the PostgreSQL rules: unique ID and e-mail, all-or-nothing import.
class FakeRepository : public StudentRepository {
public:
    std::map<int, Student> rows;

    void add(const Student& s) override {
        if (rows.count(s.id)) throw ConflictError("duplicate id");
        for (const auto& [id, r] : rows) {
            if (r.email == s.email) throw ConflictError("duplicate email");
        }
        rows[s.id] = s;
    }
    void addAll(const std::vector<Student>& list) override {
        auto backup = rows;
        try {
            for (const auto& s : list) add(s);
        } catch (...) {
            rows = backup;  // rollback
            throw;
        }
    }
    std::optional<Student> findById(int id) override {
        auto it = rows.find(id);
        if (it == rows.end()) return std::nullopt;
        return it->second;
    }
    std::vector<Student> list(const std::optional<std::string>& dept) override {
        std::vector<Student> out;
        for (const auto& [id, s] : rows) {
            if (!dept || s.department == *dept) out.push_back(s);
        }
        return out;
    }
    Student update(int id, const StudentUpdate& c) override {
        auto it = rows.find(id);
        if (it == rows.end()) throw NotFoundError("not found");
        if (c.name) it->second.name = *c.name;
        if (c.surname) it->second.surname = *c.surname;
        if (c.department) it->second.department = *c.department;
        if (c.email) it->second.email = *c.email;
        return it->second;
    }
    void remove(int id) override {
        if (rows.erase(id) == 0) throw NotFoundError("not found");
    }
};

struct AppFixture : ::testing::Test {
    FakeRepository repo;
    std::ostringstream out;
    std::istringstream in;

    void run(const std::vector<std::string>& args) { App(repo, out, in).run(parseArgs(args)); }
    void addAli() {
        run({"add", "--id", "1001", "--name", "Ali", "--surname", "Yilmaz", "--dept", "cse", "--email",
             "Ali@School.edu"});
    }
};

}  // namespace

TEST(ParseArgs, ParsesSpaceAndEqualsForms) {
    const auto cmd = parseArgs({"update", "--id", "5", "--email=a@b.com"});
    EXPECT_EQ(cmd.name, "update");
    EXPECT_EQ(cmd.get("id"), "5");
    EXPECT_EQ(cmd.get("email"), "a@b.com");
}

TEST(ParseArgs, RejectsUnknownCommandAndOptions) {
    EXPECT_THROW(parseArgs({}), UsageError);
    EXPECT_THROW(parseArgs({"remove", "--id", "1"}), UsageError);
    EXPECT_THROW(parseArgs({"list", "--id", "1"}), UsageError);
    EXPECT_THROW(parseArgs({"delete", "1"}), UsageError);
}

TEST(ParseArgs, ReportsMissingRequiredAndMissingValue) {
    EXPECT_THROW(parseArgs({"add", "--id", "1", "--name", "Ali"}), UsageError);
    EXPECT_THROW(parseArgs({"delete", "--id"}), UsageError);
    EXPECT_THROW(parseArgs({"get", "--id", "1", "--id", "2"}), UsageError);
}

TEST(ParseArgs, HelpAndVersionAliases) {
    EXPECT_EQ(parseArgs({"--help"}).name, "help");
    EXPECT_EQ(parseArgs({"--version"}).name, "version");
}

TEST_F(AppFixture, AddNormalisesAndStores) {
    addAli();
    ASSERT_EQ(repo.rows.count(1001), 1u);
    EXPECT_EQ(repo.rows[1001].department, "CSE");
    EXPECT_EQ(repo.rows[1001].email, "ali@school.edu");
    EXPECT_NE(out.str().find("added"), std::string::npos);
}

TEST_F(AppFixture, AddRejectsInvalidEmailWithoutTouchingRepository) {
    EXPECT_THROW(run({"add", "--id", "1", "--name", "A", "--surname", "B", "--dept", "CSE", "--email", "bad"}),
                 ValidationError);
    EXPECT_TRUE(repo.rows.empty());
}

TEST_F(AppFixture, ListPrintsTableAndFiltersByDepartment) {
    addAli();
    run({"add", "--id", "1002", "--name", "Ayşe", "--surname", "Kaya", "--dept", "EE", "--email", "ayse@school.edu"});
    out.str("");
    run({"list", "--dept", "ee"});
    EXPECT_NE(out.str().find("Ayşe"), std::string::npos);
    EXPECT_EQ(out.str().find("Yilmaz"), std::string::npos);
    EXPECT_NE(out.str().find("1 student"), std::string::npos);
}

TEST_F(AppFixture, UpdateChangesOnlyGivenFields) {
    addAli();
    run({"update", "--id", "1001", "--email", "ali.yilmaz@school.edu"});
    EXPECT_EQ(repo.rows[1001].email, "ali.yilmaz@school.edu");
    EXPECT_EQ(repo.rows[1001].name, "Ali");
}

TEST_F(AppFixture, GetUpdateDeleteReportNotFound) {
    EXPECT_THROW(run({"get", "--id", "42"}), NotFoundError);
    EXPECT_THROW(run({"update", "--id", "42", "--name", "X"}), NotFoundError);
    EXPECT_THROW(run({"delete", "--id", "42"}), NotFoundError);
}

TEST_F(AppFixture, DeleteRemovesStudent) {
    addAli();
    run({"delete", "--id", "1001"});
    EXPECT_TRUE(repo.rows.empty());
}

TEST_F(AppFixture, ImportFromStdinIsAllOrNothing) {
    addAli();
    in.str("id,name,surname,department,email\n2001,Can,Demir,CSE,can@school.edu\n1001,Dup,Id,CSE,dup@school.edu\n");
    EXPECT_THROW(run({"import", "--file", "-"}), ConflictError);
    EXPECT_EQ(repo.rows.size(), 1u);  // 2001 was rolled back
}

TEST(Csv, SkipsHeaderAndBlankLinesAndHandlesCrlf) {
    std::istringstream in("id,name,surname,department,email\r\n\r\n1,Ali,Veli,cse,ali@x.com\r\n");
    const auto rows = parseStudentsCsv(in);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].department, "CSE");
}

TEST(Csv, ReportsLineNumberOfInvalidRecord) {
    std::istringstream in("1,Ali,Veli,CSE,ali@x.com\n2,Ayşe,Kaya,EE,not-an-email\n");
    try {
        parseStudentsCsv(in);
        FAIL() << "expected ValidationError";
    } catch (const ValidationError& e) {
        EXPECT_NE(std::string(e.what()).find("line 2"), std::string::npos) << e.what();
    }
}

TEST(Csv, RejectsDuplicatesInsideFileAndWrongFieldCount) {
    std::istringstream dup("1,A,B,CSE,a@x.com\n1,C,D,CSE,c@x.com\n");
    EXPECT_THROW(parseStudentsCsv(dup), ValidationError);
    std::istringstream fields("1,A,B,CSE\n");
    EXPECT_THROW(parseStudentsCsv(fields), ValidationError);
    std::istringstream empty("id,name,surname,department,email\n");
    EXPECT_THROW(parseStudentsCsv(empty), ValidationError);
}
