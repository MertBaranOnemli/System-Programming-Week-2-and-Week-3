#pragma once
// Minimal self-written test framework (no external dependency).
//
//   TEST(name) { CHECK(cond); CHECK_EQ(a, b); CHECK_THROWS_AS(expr, Type); }
//
// A test binary runs every test, or one test when its name is passed:
//   ./unit_tests                 # all
//   ./unit_tests id_valid        # one   (CTest calls it this way)
//   ./unit_tests --list
// CMake scans the sources for TEST(...) lines and registers each test
// separately with CTest, so `ctest` reports every test case on its own.

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace sistest {

struct Failure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

// Optional hooks (used by the integration tests for DB setup / cleanup)
inline std::function<void()>& before_each() {
    static std::function<void()> hook;
    return hook;
}
inline std::function<void()>& after_all() {
    static std::function<void()> hook;
    return hook;
}

struct Registrar {
    Registrar(std::string name, std::function<void()> body) {
        registry().push_back({std::move(name), std::move(body)});
    }
};

inline std::string location(const char* file, int line) {
    return std::string(file) + ":" + std::to_string(line) + ": ";
}

inline bool run_one(const TestCase& test) {
    std::cout << "[ RUN  ] " << test.name << '\n';
    try {
        if (before_each()) {
            before_each()();
        }
        test.body();
        std::cout << "[  OK  ] " << test.name << '\n';
        return true;
    } catch (const Failure& f) {
        std::cout << "[ FAIL ] " << test.name << "\n         " << f.what() << '\n';
    } catch (const std::exception& e) {
        std::cout << "[ FAIL ] " << test.name << "\n         unexpected exception: " << e.what()
                  << '\n';
    }
    return false;
}

inline int run_main(int argc, char** argv) {
    const std::vector<std::string> args(argv + 1, argv + argc);
    if (!args.empty() && args[0] == "--list") {
        for (const auto& t : registry()) {
            std::cout << t.name << '\n';
        }
        return 0;
    }

    int run = 0;
    int failed = 0;
    for (const auto& t : registry()) {
        if (!args.empty() && args[0] != t.name) {
            continue;
        }
        ++run;
        if (!run_one(t)) {
            ++failed;
        }
    }
    if (after_all()) {
        try {
            after_all()();
        } catch (const std::exception& e) {
            std::cout << "warning: cleanup failed: " << e.what() << '\n';
        }
    }

    if (run == 0) {
        std::cout << "no test matched '" << (args.empty() ? "" : args[0]) << "'\n";
        return 1;
    }
    std::cout << "\n" << (run - failed) << "/" << run << " test(s) passed\n";
    return failed == 0 ? 0 : 1;
}

}  // namespace sistest

#define TEST(name)                                                        \
    static void name();                                                   \
    static const ::sistest::Registrar registrar_##name(#name, name);      \
    static void name()

#define CHECK(expr)                                                                  \
    do {                                                                             \
        if (!(expr)) {                                                               \
            throw ::sistest::Failure(::sistest::location(__FILE__, __LINE__) +      \
                                     "CHECK(" #expr ") failed");                     \
        }                                                                            \
    } while (0)

#define CHECK_EQ(actual, expected)                                                   \
    do {                                                                             \
        const auto a_ = (actual);   /* copies: safe even for temporaries */      \
        const auto e_ = (expected);                                                  \
        if (!(a_ == e_)) {                                                           \
            std::ostringstream msg_;                                                 \
            msg_ << ::sistest::location(__FILE__, __LINE__) << "CHECK_EQ(" #actual   \
                 << ", " #expected ") failed: got '" << a_ << "', expected '" << e_  \
                 << "'";                                                             \
            throw ::sistest::Failure(msg_.str());                                    \
        }                                                                            \
    } while (0)

#define CHECK_THROWS_AS(expr, ExceptionType)                                         \
    do {                                                                             \
        bool thrown_ = false;                                                        \
        try {                                                                        \
            (void)(expr);                                                            \
        } catch (const ExceptionType&) {                                             \
            thrown_ = true;                                                          \
        } catch (const std::exception& other_) {                                     \
            throw ::sistest::Failure(::sistest::location(__FILE__, __LINE__) +      \
                                     #expr " threw a different exception: " +       \
                                     other_.what());                                 \
        }                                                                            \
        if (!thrown_) {                                                              \
            throw ::sistest::Failure(::sistest::location(__FILE__, __LINE__) +      \
                                     #expr " did not throw " #ExceptionType);        \
        }                                                                            \
    } while (0)
