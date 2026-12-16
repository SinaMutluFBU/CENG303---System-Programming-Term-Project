#pragma once

#include <optional>
#include <string>

namespace sis {

// A student record as stored in the database.
struct Student {
    int id{0};
    std::string name;
    std::string surname;
    std::string department;
    std::string email;
};

inline bool operator==(const Student& a, const Student& b) {
    return a.id == b.id && a.name == b.name && a.surname == b.surname &&
           a.department == b.department && a.email == b.email;
}

// A partial update: only the fields that are set are changed.
struct StudentUpdate {
    std::optional<std::string> name;
    std::optional<std::string> surname;
    std::optional<std::string> department;
    std::optional<std::string> email;

    bool empty() const { return !name && !surname && !department && !email; }
};

}  // namespace sis
