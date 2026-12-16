#pragma once

#include <string>

#include "sis/student.hpp"

namespace sis::validator {

// Each function either returns the normalised value or throws ValidationError
// with a message that tells the user what is wrong.

// Parses a positive integer student ID (1 .. 2147483647).
int parseId(const std::string& text);

// Letters (including non-ASCII letters such as Turkish characters), spaces,
// hyphens and apostrophes; 1..50 characters. Surrounding spaces are trimmed.
std::string name(const std::string& value, const std::string& field);

// Department code: 2..10 ASCII letters, returned in upper case (e.g. "cse" -> "CSE").
std::string department(const std::string& value);

// Basic structural e-mail check, max 254 characters, returned in lower case.
std::string email(const std::string& value);

// Validates and normalises every field of a complete student record.
Student student(const Student& raw);

// Validates and normalises the fields that are present in an update.
StudentUpdate update(const StudentUpdate& raw);

}  // namespace sis::validator
