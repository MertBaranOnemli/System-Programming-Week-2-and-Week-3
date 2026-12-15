#include "sis/validation.hpp"

#include <algorithm>
#include <cctype>
#include <regex>

#include "sis/errors.hpp"

namespace sis {
namespace {

constexpr std::size_t kMaxNameBytes = 50;
constexpr std::size_t kMaxEmailLength = 100;
constexpr std::size_t kMaxIdDigits = 9;

bool is_ascii_letter(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

}  // namespace

std::string trim(const std::string& text) {
    const char* whitespace = " \t\r\n\f\v";
    const auto first = text.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }
    const auto last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

int parse_id(const std::string& raw) {
    const std::string value = trim(raw);
    if (value.empty()) {
        throw ValidationError("id is required");
    }
    const bool all_digits = std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
    if (!all_digits || value.size() > kMaxIdDigits) {
        throw ValidationError("id must be a whole number between 1 and 999999999 (got '" +
                              raw + "')");
    }
    const long id = std::stol(value);
    if (id <= 0) {
        throw ValidationError("id must be greater than 0");
    }
    return static_cast<int>(id);
}

std::string validate_person_name(const std::string& raw, const std::string& field) {
    const std::string value = trim(raw);
    if (value.empty()) {
        throw ValidationError(field + " is required");
    }
    if (value.size() > kMaxNameBytes) {
        throw ValidationError(field + " is too long (max 50 characters)");
    }
    bool has_letter = false;
    for (unsigned char c : value) {
        // Bytes >= 0x80 are parts of UTF-8 multi-byte letters (ç, ğ, ı, İ, ö, ş, ü ...)
        if (is_ascii_letter(c) || c >= 0x80) {
            has_letter = true;
        } else if (c != ' ' && c != '-' && c != '\'' && c != '.') {
            throw ValidationError(field + " may only contain letters, spaces, '-', ''' and '.' (got '" +
                                  raw + "')");
        }
    }
    if (!has_letter) {
        throw ValidationError(field + " must contain at least one letter");
    }
    return value;
}

std::string validate_department(const std::string& raw) {
    std::string value = trim(raw);
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    if (value.size() < 2 || value.size() > 10) {
        throw ValidationError("department must be 2-10 characters (got '" + raw + "')");
    }
    if (!is_ascii_letter(static_cast<unsigned char>(value[0]))) {
        throw ValidationError("department must start with a letter (got '" + raw + "')");
    }
    for (unsigned char c : value) {
        if (!is_ascii_letter(c) && std::isdigit(c) == 0) {
            throw ValidationError("department may only contain letters and digits (got '" + raw +
                                  "')");
        }
    }
    return value;
}

std::string validate_email(const std::string& raw) {
    std::string value = trim(raw);
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    if (value.empty()) {
        throw ValidationError("email is required");
    }
    if (value.size() > kMaxEmailLength) {
        throw ValidationError("email is too long (max 100 characters)");
    }
    static const std::regex pattern(
        R"(^[a-z0-9_%+-]+(\.[a-z0-9_%+-]+)*@[a-z0-9-]+(\.[a-z0-9-]+)*\.[a-z]{2,}$)");
    if (!std::regex_match(value, pattern)) {
        throw ValidationError("email is not a valid address (got '" + raw + "')");
    }
    return value;
}

}  // namespace sis
