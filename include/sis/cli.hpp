#pragma once

#include <istream>
#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "sis/repository.hpp"

namespace sis {

// A parsed command line: `sis <name> --key value --key2=value2 ...`
struct Command {
    std::string name;
    std::map<std::string, std::string> options;

    bool has(const std::string& key) const { return options.count(key) != 0; }
    const std::string& get(const std::string& key) const;  // throws UsageError if missing
};

// Parses arguments (without the program name). Checks that the command
// exists, that only allowed options are used and that required ones are given.
Command parseArgs(const std::vector<std::string>& args);

// Help text shown by `sis help`.
std::string usage();

// Reads "id,name,surname,department,email" lines. A header line starting with
// "id" and blank lines are skipped. Every record is validated; the first
// invalid line raises ValidationError with its line number.
std::vector<Student> parseStudentsCsv(std::istream& in);

// Executes a parsed command against a repository and prints the result.
// Errors are reported by throwing SisError subclasses.
class App {
public:
    App(StudentRepository& repo, std::ostream& out, std::istream& in);
    void run(const Command& cmd);

private:
    void add(const Command& cmd);
    void get(const Command& cmd);
    void list(const Command& cmd);
    void update(const Command& cmd);
    void remove(const Command& cmd);
    void import(const Command& cmd);

    void printTable(const std::vector<Student>& students);

    StudentRepository& repo_;
    std::ostream& out_;
    std::istream& in_;
};

}  // namespace sis
