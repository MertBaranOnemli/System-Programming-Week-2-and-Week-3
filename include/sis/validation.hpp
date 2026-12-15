#pragma once

#include <string>

namespace sis {

// Input validation. Every function either returns the cleaned value
// (trimmed / normalised) or throws sis::ValidationError with a message
// that can be shown to the user as-is.
//
// Validation happens BEFORE any database access, so bad input never
// reaches PostgreSQL. The database schema has CHECK / UNIQUE constraints
// as a second line of defence.

// Removes leading and trailing whitespace.
std::string trim(const std::string& text);

// Positive whole number, 1 .. 999999999 (digits only, no sign).
int parse_id(const std::string& raw);

// Name or surname: 1-50 bytes, letters (incl. Turkish UTF-8 letters),
// spaces, hyphen, apostrophe and dot. `field` is used in error messages.
std::string validate_person_name(const std::string& raw, const std::string& field);

// Department code: 2-10 characters, letters and digits, starts with a
// letter. Returned in upper case ("cse" -> "CSE").
std::string validate_department(const std::string& raw);

// E-mail address: local@domain.tld, at most 100 characters.
// Returned in lower case.
std::string validate_email(const std::string& raw);

}  // namespace sis
