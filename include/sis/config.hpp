#pragma once

#include <string>

namespace sis {

// Database connection settings, read from environment variables.
//
//   SIS_DB_HOST      (default "sis-db")
//   SIS_DB_PORT      (default "5432")
//   SIS_DB_NAME      (default "sis")
//   SIS_DB_USER      (default "sis_user")
//   SIS_DB_PASSWORD  (required)
//   SIS_DB_SCHEMA    (optional; used by integration tests to isolate data)
struct DbConfig {
    std::string host{"sis-db"};
    std::string port{"5432"};
    std::string dbname{"sis"};
    std::string user{"sis_user"};
    std::string password;
    std::string schema;
    int connectTimeoutSeconds{5};

    // Reads the variables above, using `prefix` instead of "SIS_DB_" if given.
    static DbConfig fromEnv(const std::string& prefix = "SIS_DB_");

    // libpq key=value connection string with every value safely quoted.
    std::string connectionString() const;

    // Same as connectionString() but with the password masked, for logs.
    std::string describe() const;
};

}  // namespace sis
