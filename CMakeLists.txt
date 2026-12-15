cmake_minimum_required(VERSION 3.16)

project(sis
    VERSION 1.0.0
    DESCRIPTION "Student Information System (C++ CLI + PostgreSQL)"
    LANGUAGES CXX)

# libpqxx 7.x requires C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(SIS_BUILD_TESTS "Build unit and integration tests" ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

set(SIS_WARNINGS -Wall -Wextra -Wpedantic)

# ---------------------------------------------------------------------------
# Core library: all application logic. The CLI and the tests link to it.
# ---------------------------------------------------------------------------
add_library(sis_core
    src/cli.cpp
    src/commands.cpp
    src/config.cpp
    src/database.cpp
    src/logger.cpp
    src/student_repository.cpp
    src/validation.cpp)
target_include_directories(sis_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(sis_core PUBLIC PkgConfig::PQXX)
target_compile_definitions(sis_core PUBLIC SIS_VERSION="${PROJECT_VERSION}")
target_compile_options(sis_core PRIVATE ${SIS_WARNINGS})

# ---------------------------------------------------------------------------
# CLI executable
# ---------------------------------------------------------------------------
add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)
target_compile_options(sis PRIVATE ${SIS_WARNINGS})
install(TARGETS sis RUNTIME DESTINATION bin)

# ---------------------------------------------------------------------------
# Tests
#   ctest -L unit          unit tests (no database)
#   ctest -L integration   integration tests (need PostgreSQL, see scripts/test.sh)
# Every TEST(name) found in the sources is registered as its own CTest test.
# ---------------------------------------------------------------------------
# The tests/ folder arrives in its own pull request; until then build without it.
if(SIS_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_framework.hpp")
    enable_testing()

    function(sis_register_tests target label)
        foreach(src IN LISTS ARGN)
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${src})
            file(STRINGS ${src} test_lines REGEX "^TEST\\([A-Za-z0-9_]+\\)")
            foreach(line IN LISTS test_lines)
                string(REGEX REPLACE "^TEST\\(([A-Za-z0-9_]+)\\).*" "\\1" test_name "${line}")
                add_test(NAME ${label}.${test_name} COMMAND ${target} ${test_name})
                set_tests_properties(${label}.${test_name} PROPERTIES LABELS ${label})
                if(label STREQUAL "integration")
                    # share one database schema -> never run in parallel
                    set_tests_properties(${label}.${test_name} PROPERTIES RUN_SERIAL TRUE)
                endif()
            endforeach()
        endforeach()
    endfunction()

    set(UNIT_TEST_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/test_validation.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/test_cli.cpp)
    add_executable(unit_tests tests/unit/main.cpp ${UNIT_TEST_SOURCES})
    target_include_directories(unit_tests PRIVATE tests)
    target_link_libraries(unit_tests PRIVATE sis_core)
    target_compile_options(unit_tests PRIVATE ${SIS_WARNINGS})
    sis_register_tests(unit_tests unit ${UNIT_TEST_SOURCES})

    set(INTEGRATION_TEST_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/test_repository.cpp)
    add_executable(integration_tests ${INTEGRATION_TEST_SOURCES})
    target_include_directories(integration_tests PRIVATE tests)
    target_link_libraries(integration_tests PRIVATE sis_core)
    target_compile_options(integration_tests PRIVATE ${SIS_WARNINGS})
    sis_register_tests(integration_tests integration ${INTEGRATION_TEST_SOURCES})
endif()
