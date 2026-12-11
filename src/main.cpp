// Entry point of the SIS command-line application.
// Database layer in place: init creates the schema. CRUD commands follow.
#include <exception>
#include <iostream>
#include <string>

#include "sis/config.hpp"
#include "sis/errors.hpp"
#include "sis/logger.hpp"
#include "sis/pg_repository.hpp"
#include "sis/version.hpp"

int main(int argc, char* argv[]) {
    using namespace sis;
    Logger& log = Logger::instance();
    log.configureFromEnv();

    const std::string command = argc > 1 ? argv[1] : "help";
    if (command == "help" || command == "--help") {
        std::cout << "Usage: sis <help|version|init>\n"
                     "  init   create the students table if it does not exist\n";
        return 0;
    }
    if (command == "version" || command == "--version") {
        std::cout << "sis " << kVersion << '\n';
        return 0;
    }

    try {
        if (command != "init") throw UsageError("Command '" + command + "' is not implemented yet.");
        const DbConfig config = DbConfig::fromEnv();
        PgStudentRepository repo(config);
        repo.ensureSchema();
        log.info("init schema ok on " + config.describe());
        std::cout << "Database is ready (" << config.describe() << ").\n";
        return 0;
    } catch (const SisError& e) {
        log.error("command=" + command + " failed: " + e.what());
        std::cerr << "error: " << e.what() << '\n';
        return static_cast<int>(e.code());
    } catch (const std::exception& e) {
        log.error("command=" + command + " unexpected: " + e.what());
        std::cerr << "unexpected error: " << e.what() << '\n';
        return static_cast<int>(ExitCode::Unexpected);
    }
}
