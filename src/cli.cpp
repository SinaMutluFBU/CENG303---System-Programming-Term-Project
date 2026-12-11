#include "sis/cli.hpp"

#include <algorithm>
#include <fstream>
#include <set>
#include <sstream>

#include "sis/errors.hpp"
#include "sis/logger.hpp"
#include "sis/validator.hpp"

namespace sis {
namespace {

struct CommandSpec {
    std::set<std::string> required;
    std::set<std::string> optional;
};

const std::map<std::string, CommandSpec>& specs() {
    static const std::map<std::string, CommandSpec> s = {
        {"add", {{"id", "name", "surname", "dept", "email"}, {}}},
        {"get", {{"id"}, {}}},
        {"list", {{}, {"dept"}}},
        {"update", {{"id"}, {"name", "surname", "dept", "email"}}},
        {"delete", {{"id"}, {}}},
        {"import", {{"file"}, {}}},
        {"init", {{}, {}}},
        {"help", {{}, {}}},
        {"version", {{}, {}}},
    };
    return s;
}

std::size_t displayWidth(const std::string& s) {
    return static_cast<std::size_t>(std::count_if(s.begin(), s.end(), [](char c) {
        return (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    }));
}

std::string pad(const std::string& s, std::size_t width) {
    const std::size_t w = displayWidth(s);
    return w >= width ? s : s + std::string(width - w, ' ');
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    std::istringstream ss(line);
    while (std::getline(ss, field, ',')) fields.push_back(field);
    if (!line.empty() && line.back() == ',') fields.emplace_back();
    return fields;
}

}  // namespace

const std::string& Command::get(const std::string& key) const {
    const auto it = options.find(key);
    if (it == options.end()) throw UsageError("Missing option --" + key + ".");
    return it->second;
}

Command parseArgs(const std::vector<std::string>& args) {
    if (args.empty()) throw UsageError("No command given. Run 'sis help' for usage.");

    Command cmd;
    cmd.name = args[0];
    if (cmd.name == "--help" || cmd.name == "-h") cmd.name = "help";
    if (cmd.name == "--version") cmd.name = "version";

    const auto specIt = specs().find(cmd.name);
    if (specIt == specs().end()) {
        throw UsageError("Unknown command '" + cmd.name + "'. Run 'sis help' for usage.");
    }
    const CommandSpec& spec = specIt->second;

    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg.rfind("--", 0) != 0 || arg.size() < 3) {
            throw UsageError("Unexpected argument '" + arg + "'. Options look like --name value.");
        }
        std::string key = arg.substr(2);
        std::string value;
        const auto eq = key.find('=');
        if (eq != std::string::npos) {
            value = key.substr(eq + 1);
            key = key.substr(0, eq);
        } else {
            if (i + 1 >= args.size()) throw UsageError("Option --" + key + " needs a value.");
            value = args[++i];
        }
        if (spec.required.count(key) == 0 && spec.optional.count(key) == 0) {
            throw UsageError("Option --" + key + " is not valid for '" + cmd.name + "'.");
        }
        if (cmd.options.count(key) != 0) throw UsageError("Option --" + key + " given twice.");
        cmd.options[key] = value;
    }

    for (const auto& key : spec.required) {
        if (cmd.options.count(key) == 0) {
            throw UsageError("'" + cmd.name + "' requires --" + key + ". Run 'sis help' for usage.");
        }
    }
    return cmd;
}

std::string usage() {
    return
        "Student Information System (SIS)\n"
        "\n"
        "Usage: sis <command> [options]\n"
        "\n"
        "Commands:\n"
        "  add     --id <n> --name <text> --surname <text> --dept <code> --email <addr>\n"
        "  get     --id <n>\n"
        "  list    [--dept <code>]\n"
        "  update  --id <n> [--name <text>] [--surname <text>] [--dept <code>] [--email <addr>]\n"
        "  delete  --id <n>\n"
        "  import  --file <path.csv | ->   all rows are stored in one transaction, or none\n"
        "  init                            create the database table if it does not exist\n"
        "  help | version\n"
        "\n"
        "Exit codes: 0 ok, 2 invalid input, 3 not found, 4 duplicate, 5 database error\n";
}

std::vector<Student> parseStudentsCsv(std::istream& in) {
    std::vector<Student> students;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find_first_not_of(" \t") == std::string::npos) continue;

        auto fields = splitCsvLine(line);
        if (lineNo == 1 && !fields.empty()) {
            std::string first = fields[0];
            std::transform(first.begin(), first.end(), first.begin(), [](unsigned char c) { return std::tolower(c); });
            if (first == "id") continue;  // header
        }
        const std::string where = "CSV line " + std::to_string(lineNo) + ": ";
        if (fields.size() != 5) {
            throw ValidationError(where + "expected 5 fields (id,name,surname,department,email), got " +
                                  std::to_string(fields.size()) + ".");
        }
        try {
            Student raw{validator::parseId(fields[0]), fields[1], fields[2], fields[3], fields[4]};
            students.push_back(validator::student(raw));
        } catch (const ValidationError& e) {
            throw ValidationError(where + e.what());
        }
    }
    if (students.empty()) throw ValidationError("The CSV file contains no student records.");

    std::set<int> ids;
    std::set<std::string> emails;
    for (const auto& s : students) {
        if (!ids.insert(s.id).second) {
            throw ValidationError("The CSV file contains ID " + std::to_string(s.id) + " more than once.");
        }
        if (!emails.insert(s.email).second) {
            throw ValidationError("The CSV file contains e-mail " + s.email + " more than once.");
        }
    }
    return students;
}

App::App(StudentRepository& repo, std::ostream& out, std::istream& in) : repo_(repo), out_(out), in_(in) {}

void App::run(const Command& cmd) {
    if (cmd.name == "add") return add(cmd);
    if (cmd.name == "get") return get(cmd);
    if (cmd.name == "list") return list(cmd);
    if (cmd.name == "update") return update(cmd);
    if (cmd.name == "delete") return remove(cmd);
    if (cmd.name == "import") return import(cmd);
    throw UsageError("Command '" + cmd.name + "' cannot be run here.");
}

void App::add(const Command& cmd) {
    Student raw{validator::parseId(cmd.get("id")), cmd.get("name"), cmd.get("surname"), cmd.get("dept"),
                cmd.get("email")};
    const Student s = validator::student(raw);
    repo_.add(s);
    Logger::instance().info("add id=" + std::to_string(s.id) + " dept=" + s.department);
    out_ << "Student " << s.id << " (" << s.name << " " << s.surname << ") added.\n";
}

void App::get(const Command& cmd) {
    const int id = validator::parseId(cmd.get("id"));
    const auto s = repo_.findById(id);
    if (!s) throw NotFoundError("No student with ID " + std::to_string(id) + ".");
    printTable({*s});
}

void App::list(const Command& cmd) {
    std::optional<std::string> dept;
    if (cmd.has("dept")) dept = validator::department(cmd.get("dept"));
    const auto students = repo_.list(dept);
    Logger::instance().debug("list count=" + std::to_string(students.size()));
    if (students.empty()) {
        out_ << (dept ? "No students in department " + *dept + ".\n" : std::string("No students found.\n"));
        return;
    }
    printTable(students);
    out_ << students.size() << (students.size() == 1 ? " student\n" : " students\n");
}

void App::update(const Command& cmd) {
    const int id = validator::parseId(cmd.get("id"));
    StudentUpdate raw;
    if (cmd.has("name")) raw.name = cmd.get("name");
    if (cmd.has("surname")) raw.surname = cmd.get("surname");
    if (cmd.has("dept")) raw.department = cmd.get("dept");
    if (cmd.has("email")) raw.email = cmd.get("email");
    const StudentUpdate changes = validator::update(raw);
    const Student s = repo_.update(id, changes);
    Logger::instance().info("update id=" + std::to_string(id));
    out_ << "Student " << id << " updated.\n";
    printTable({s});
}

void App::remove(const Command& cmd) {
    const int id = validator::parseId(cmd.get("id"));
    repo_.remove(id);
    Logger::instance().info("delete id=" + std::to_string(id));
    out_ << "Student " << id << " deleted.\n";
}

void App::import(const Command& cmd) {
    const std::string& path = cmd.get("file");
    std::vector<Student> students;
    if (path == "-") {
        students = parseStudentsCsv(in_);
    } else {
        std::ifstream file(path);
        if (!file) throw UsageError("Cannot open file '" + path + "'.");
        students = parseStudentsCsv(file);
    }
    repo_.addAll(students);
    Logger::instance().info("import count=" + std::to_string(students.size()));
    out_ << students.size() << " students imported in one transaction.\n";
}

void App::printTable(const std::vector<Student>& students) {
    const std::vector<std::string> headers = {"ID", "NAME", "SURNAME", "DEPT", "EMAIL"};
    std::vector<std::size_t> w;
    for (const auto& h : headers) w.push_back(h.size());
    for (const auto& s : students) {
        w[0] = std::max(w[0], std::to_string(s.id).size());
        w[1] = std::max(w[1], displayWidth(s.name));
        w[2] = std::max(w[2], displayWidth(s.surname));
        w[3] = std::max(w[3], displayWidth(s.department));
        w[4] = std::max(w[4], displayWidth(s.email));
    }
    auto line = [&](const std::vector<std::string>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            out_ << (i + 1 == cells.size() ? cells[i] : pad(cells[i], w[i]) + "  ");
        }
        out_ << '\n';
    };
    line(headers);
    std::size_t total = 0;
    for (auto x : w) total += x;
    out_ << std::string(total + 2 * (w.size() - 1), '-') << '\n';
    for (const auto& s : students) line({std::to_string(s.id), s.name, s.surname, s.department, s.email});
}

}  // namespace sis
