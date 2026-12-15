#pragma once

#include <optional>
#include <string>

namespace sis {

// One row of the `students` table.
struct Student {
    int id = 0;
    std::string name;
    std::string surname;
    std::string department;
    std::string email;
};

// A partial update: only the fields that are set are changed.
struct StudentUpdate {
    int id = 0;
    std::optional<std::string> name;
    std::optional<std::string> surname;
    std::optional<std::string> department;
    std::optional<std::string> email;

    bool has_changes() const {
        return name || surname || department || email;
    }
};

}  // namespace sis
