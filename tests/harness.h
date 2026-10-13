#pragma once
// A tiny test harness: TEST(name) registers a case, CHECK macros record failures.
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace testing {

struct Case {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

inline int& failures() {
    static int n = 0;
    return n;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

inline void report(const char* file, int line, const std::string& msg) {
    ++failures();
    std::cerr << file << ":" << line << ": " << msg << "\n";
}

}  // namespace testing

#define TEST(name)                                                       \
    static void test_##name();                                           \
    static testing::Registrar registrar_##name(#name, test_##name);      \
    static void test_##name()

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) testing::report(__FILE__, __LINE__, "CHECK failed: " #cond); \
    } while (0)

#define CHECK_EQ(a, b)                                                             \
    do {                                                                           \
        auto va = (a);                                                             \
        auto vb = (b);                                                             \
        if (!(va == vb)) {                                                         \
            testing::report(__FILE__, __LINE__,                                    \
                            std::string("CHECK_EQ failed: " #a " == " #b));        \
        }                                                                          \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                      \
    do {                                                                           \
        double va = (a);                                                           \
        double vb = (b);                                                           \
        if (!(std::fabs(va - vb) <= (eps))) {                                      \
            testing::report(__FILE__, __LINE__,                                    \
                            "CHECK_NEAR failed: " #a " = " + std::to_string(va) +  \
                                " vs " #b " = " + std::to_string(vb));             \
        }                                                                          \
    } while (0)
