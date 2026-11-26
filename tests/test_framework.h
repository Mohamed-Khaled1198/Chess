#pragma once

#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

inline void fail(const char* expr, const char* file, int line) {
    std::ostringstream oss;
    oss << file << ":" << line << ": Assertion failed: " << expr;
    throw std::runtime_error(oss.str());
}

} // namespace testfw

#define TEST_CASE(name)                                                     \
    static void test_fn_##name();                                           \
    static ::testfw::Registrar test_reg_##name(#name, test_fn_##name);      \
    static void test_fn_##name()

#define CHECK_TRUE(expr)                                                    \
    do {                                                                    \
        if (!(expr)) ::testfw::fail(#expr, __FILE__, __LINE__);             \
    } while (false)

#define CHECK_FALSE(expr) CHECK_TRUE(!(expr))

#define CHECK_EQ(a, b)                                                      \
    do {                                                                    \
        if (!((a) == (b))) ::testfw::fail(#a " == " #b, __FILE__, __LINE__);\
    } while (false)
