#include "sis/validator.hpp"

#include <algorithm>
#include <cctype>
#include <climits>
#include <regex>

#include "sis/errors.hpp"

namespace sis::validator {
namespace {

std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

// Number of characters in a UTF-8 string (counts lead bytes only).
std::size_t utf8Length(const std::string& s) {
    return static_cast<std::size_t>(std::count_if(s.begin(), s.end(), [](char c) {
        return (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    }));
}

}  // namespace

int parseId(const std::string& text) {
    const std::string t = trim(text);
    if (t.empty()) throw ValidationError("Student ID is required.");
    if (!std::all_of(t.begin(), t.end(), [](unsigned char c) { return std::isdigit(c); })) {
        throw ValidationError("Student ID must be a positive whole number, got '" + text + "'.");
    }
    if (t.size() > 10) throw ValidationError("Student ID is too large.");
    const long long v = std::stoll(t);
    if (v < 1 || v > INT_MAX) {
        throw ValidationError("Student ID must be between 1 and " + std::to_string(INT_MAX) + ".");
    }
    return static_cast<int>(v);
}

std::string name(const std::string& value, const std::string& field) {
    const std::string v = trim(value);
    if (v.empty()) throw ValidationError(field + " is required.");
    if (utf8Length(v) > 50) throw ValidationError(field + " must be at most 50 characters.");
    for (unsigned char c : v) {
        const bool ok = std::isalpha(c) || c >= 0x80 || c == ' ' || c == '-' || c == '\'';
        if (!ok) {
            throw ValidationError(field + " may contain only letters, spaces, '-' and \"'\".");
        }
    }
    return v;
}

std::string department(const std::string& value) {
    std::string v = trim(value);
    if (v.size() < 2 || v.size() > 10 ||
        !std::all_of(v.begin(), v.end(), [](unsigned char c) { return std::isalpha(c) && c < 0x80; })) {
        throw ValidationError("Department must be a code of 2-10 letters, e.g. CSE.");
    }
    std::transform(v.begin(), v.end(), v.begin(), [](unsigned char c) { return std::toupper(c); });
    return v;
}

std::string email(const std::string& value) {
    std::string v = trim(value);
    static const std::regex pattern(R"(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9\-]+(\.[A-Za-z0-9\-]+)*\.[A-Za-z]{2,}$)");
    if (v.empty()) throw ValidationError("E-mail is required.");
    if (v.size() > 254 || !std::regex_match(v, pattern) || v.find("..") != std::string::npos) {
        throw ValidationError("E-mail '" + value + "' is not a valid address.");
    }
    std::transform(v.begin(), v.end(), v.begin(), [](unsigned char c) { return std::tolower(c); });
    return v;
}

Student student(const Student& raw) {
    if (raw.id < 1) throw ValidationError("Student ID must be a positive whole number.");
    Student s;
    s.id = raw.id;
    s.name = name(raw.name, "Name");
    s.surname = name(raw.surname, "Surname");
    s.department = department(raw.department);
    s.email = email(raw.email);
    return s;
}

StudentUpdate update(const StudentUpdate& raw) {
    if (raw.empty()) {
        throw ValidationError("Nothing to update: give at least one of --name, --surname, --dept, --email.");
    }
    StudentUpdate u;
    if (raw.name) u.name = name(*raw.name, "Name");
    if (raw.surname) u.surname = name(*raw.surname, "Surname");
    if (raw.department) u.department = department(*raw.department);
    if (raw.email) u.email = email(*raw.email);
    return u;
}

}  // namespace sis::validator
