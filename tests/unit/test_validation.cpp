// Unit tests for input validation (no database needed).

#include "sis/errors.hpp"
#include "sis/validation.hpp"
#include "test_framework.hpp"

using sis::ValidationError;

TEST(trim_removes_surrounding_whitespace) {
    CHECK_EQ(sis::trim("  Ali \t\n"), std::string("Ali"));
    CHECK_EQ(sis::trim("   "), std::string(""));
}

TEST(id_valid_numbers_are_accepted) {
    CHECK_EQ(sis::parse_id("1001"), 1001);
    CHECK_EQ(sis::parse_id(" 42 "), 42);
    CHECK_EQ(sis::parse_id("999999999"), 999999999);
}

TEST(id_zero_negative_and_text_are_rejected) {
    CHECK_THROWS_AS(sis::parse_id("0"), ValidationError);
    CHECK_THROWS_AS(sis::parse_id("-5"), ValidationError);
    CHECK_THROWS_AS(sis::parse_id("12a"), ValidationError);
    CHECK_THROWS_AS(sis::parse_id("1.5"), ValidationError);
    CHECK_THROWS_AS(sis::parse_id(""), ValidationError);
}

TEST(id_too_large_is_rejected) {
    CHECK_THROWS_AS(sis::parse_id("1234567890"), ValidationError);
}

TEST(name_valid_values_are_trimmed) {
    CHECK_EQ(sis::validate_person_name("  Ali ", "name"), std::string("Ali"));
    CHECK_EQ(sis::validate_person_name("Ayşe Nur", "name"), std::string("Ayşe Nur"));
    CHECK_EQ(sis::validate_person_name("O'Brien-Smith", "surname"),
             std::string("O'Brien-Smith"));
}

TEST(name_digits_and_symbols_are_rejected) {
    CHECK_THROWS_AS(sis::validate_person_name("Ali2", "name"), ValidationError);
    CHECK_THROWS_AS(sis::validate_person_name("Ali;DROP", "name"), ValidationError);
    CHECK_THROWS_AS(sis::validate_person_name("   ", "name"), ValidationError);
    CHECK_THROWS_AS(sis::validate_person_name("---", "name"), ValidationError);
}

TEST(name_longer_than_50_is_rejected) {
    CHECK_THROWS_AS(sis::validate_person_name(std::string(51, 'a'), "name"), ValidationError);
    CHECK_EQ(sis::validate_person_name(std::string(50, 'a'), "name").size(), 50u);
}

TEST(department_is_uppercased) {
    CHECK_EQ(sis::validate_department("cse"), std::string("CSE"));
    CHECK_EQ(sis::validate_department(" Ceng "), std::string("CENG"));
    CHECK_EQ(sis::validate_department("EE2"), std::string("EE2"));
}

TEST(department_invalid_values_are_rejected) {
    CHECK_THROWS_AS(sis::validate_department("C"), ValidationError);
    CHECK_THROWS_AS(sis::validate_department("COMPUTERENG1"), ValidationError);
    CHECK_THROWS_AS(sis::validate_department("2EE"), ValidationError);
    CHECK_THROWS_AS(sis::validate_department("C-SE"), ValidationError);
}

TEST(email_valid_is_lowercased) {
    CHECK_EQ(sis::validate_email("Ali.Yilmaz@School.EDU"), std::string("ali.yilmaz@school.edu"));
    CHECK_EQ(sis::validate_email("a+b@uni.edu.tr"), std::string("a+b@uni.edu.tr"));
}

TEST(email_invalid_formats_are_rejected) {
    CHECK_THROWS_AS(sis::validate_email("ali"), ValidationError);
    CHECK_THROWS_AS(sis::validate_email("ali@"), ValidationError);
    CHECK_THROWS_AS(sis::validate_email("@school.edu"), ValidationError);
    CHECK_THROWS_AS(sis::validate_email("ali@school"), ValidationError);
    CHECK_THROWS_AS(sis::validate_email("ali..x@school.edu"), ValidationError);
    CHECK_THROWS_AS(sis::validate_email("ali yilmaz@school.edu"), ValidationError);
    CHECK_THROWS_AS(sis::validate_email(""), ValidationError);
}

TEST(email_longer_than_100_is_rejected) {
    CHECK_THROWS_AS(sis::validate_email(std::string(95, 'a') + "@x.edu"), ValidationError);
}
