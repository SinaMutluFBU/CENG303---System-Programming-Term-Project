// Entry point of the SIS command-line application.
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "sis/cli.hpp"
#include "sis/config.hpp"
#include "sis/errors.hpp"
#include "sis/logger.hpp"
#include "sis/pg_repository.hpp"
#include "sis/version.hpp"

int main(int argc, char* argv[]) {
    using namespace sis;
    Logger& log = Logger::instance();
    log.configureFromEnv();

    std::string commandName = "(none)";
    try {
        const std::vector<std::string> args(argv + 1, argv + argc);
        const Command cmd = parseArgs(args);
        commandName = cmd.name;

        if (cmd.name == "help") {
            std::cout << usage();
            return 0;
        }
        if (cmd.name == "version") {
            std::cout << "sis " << kVersion << '\n';
            return 0;
        }

        const DbConfig config = DbConfig::fromEnv();
        PgStudentRepository repo(config);
        repo.ensureSchema();

        if (cmd.name == "init") {
            log.info("init schema ok on " + config.describe());
            std::cout << "Database is ready (" << config.describe() << ").\n";
            return 0;
        }

        App(repo, std::cout, std::cin).run(cmd);
        return 0;
    } catch (const SisError& e) {
        log.error("command=" + commandName + " failed: " + e.what());
        std::cerr << "error: " << e.what() << '\n';
        return static_cast<int>(e.code());
    } catch (const std::exception& e) {
        log.error("command=" + commandName + " unexpected: " + e.what());
        std::cerr << "unexpected error: " << e.what() << '\n';
        return static_cast<int>(ExitCode::Unexpected);
    }
}
