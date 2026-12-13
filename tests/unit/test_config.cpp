#include <gtest/gtest.h>

#include <cstdlib>

#include "sis/config.hpp"
#include "sis/errors.hpp"

using namespace sis;

TEST(DbConfig, QuotesValuesSoSpecialCharactersAreSafe) {
    DbConfig c;
    c.host = "sis-db";
    c.password = "p@ss 'word'\\";
    const std::string s = c.connectionString();
    EXPECT_NE(s.find("password='p@ss \\'word\\'\\\\'"), std::string::npos) << s;
    EXPECT_NE(s.find("host='sis-db'"), std::string::npos);
    EXPECT_EQ(s.find("search_path"), std::string::npos);
}

TEST(DbConfig, AddsSearchPathWhenSchemaIsSet) {
    DbConfig c;
    c.password = "x";
    c.schema = "sis_test";
    EXPECT_NE(c.connectionString().find("options='-c search_path=sis_test'"), std::string::npos);
}

TEST(DbConfig, DescribeNeverContainsPassword) {
    DbConfig c;
    c.password = "super-secret";
    EXPECT_EQ(c.describe().find("super-secret"), std::string::npos);
}

TEST(DbConfig, FromEnvRequiresPassword) {
    ::setenv("SISCFGTEST_HOST", "db.local", 1);
    ::unsetenv("SISCFGTEST_PASSWORD");
    EXPECT_THROW(DbConfig::fromEnv("SISCFGTEST_"), DatabaseError);

    ::setenv("SISCFGTEST_PASSWORD", "pw", 1);
    const auto c = DbConfig::fromEnv("SISCFGTEST_");
    EXPECT_EQ(c.host, "db.local");
    EXPECT_EQ(c.port, "5432");
}
