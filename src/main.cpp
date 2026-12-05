// Entry point of the SIS command-line application.
// First version: help, version and a database connectivity check (init).
// CRUD commands are added in week 3.
#include <iostream>
#include <pqxx/pqxx>
#include <string>

#include "sis/config.hpp"
#include "sis/errors.hpp"
#include "sis/version.hpp"

int main(int argc, char* argv[]) {
    using namespace sis;
    const std::string command = argc > 1 ? argv[1] : "help";

    if (command == "help" || command == "--help") {
        std::cout << "Usage: sis <help|version|init>\n"
                     "  init   check the database connection\n";
        return 0;
    }
    if (command == "version" || command == "--version") {
        std::cout << "sis " << kVersion << '\n';
        return 0;
    }
    if (command != "init") {
        std::cerr << "error: command '" << command << "' is not implemented yet.\n";
        return static_cast<int>(ExitCode::Usage);
    }

    try {
        const DbConfig config = DbConfig::fromEnv();
        pqxx::connection conn(config.connectionString());
        pqxx::nontransaction tx(conn);
        tx.exec("SELECT 1");
        std::cout << "Database is ready (" << config.describe() << ").\n";
        return 0;
    } catch (const SisError& e) {
        std::cerr << "error: " << e.what() << '\n';
        return static_cast<int>(e.code());
    } catch (const pqxx::broken_connection& e) {
        std::cerr << "error: cannot connect to PostgreSQL: " << e.what() << '\n';
        return static_cast<int>(ExitCode::Database);
    }
}
