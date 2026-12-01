#pragma once

// ============================================================================
// Минимальная среда модульного тестирования на стандартной библиотеке C++.
// Не требует GoogleTest или других внешних зависимостей.
//
// Использование:
//   TEST_CASE(SuiteName, TestName) {
//       CHECK(condition);
//       CHECK_EQ(actual, expected);
//   }
// Тесты автоматически регистрируются, запуск — через test_framework::run_all().
// ============================================================================

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace test_framework {

struct TestCase {
    std::string suite;
    std::string name;
    void (*function)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& check_counter() {
    static int value = 0;
    return value;
}

inline int& failure_counter() {
    static int value = 0;
    return value;
}

struct Registrar {
    Registrar(const char* suite, const char* name, void (*function)()) {
        registry().push_back(TestCase{suite, name, function});
    }
};

inline void report_failure(const char* file, int line, const std::string& message) {
    ++failure_counter();
    std::cerr << file << ':' << line << ": ОШИБКА: " << message << '\n';
}

template <typename T, typename = void>
struct is_streamable : std::false_type {};

template <typename T>
struct is_streamable<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>>
    : std::true_type {};

template <typename T>
std::string describe(const T& value) {
    if constexpr (is_streamable<T>::value) {
        std::ostringstream stream;
        stream << value;
        return stream.str();
    } else {
        return "<значение не выводится>";
    }
}

inline int run_all() {
    std::cout << "Запуск модульных тестов: " << registry().size() << " шт.\n\n";

    int failed_tests = 0;
    for (const TestCase& test : registry()) {
        const int failures_before = failure_counter();
        try {
            test.function();
        } catch (const std::exception& error) {
            report_failure("", 0, "необработанное исключение в тесте: " + std::string(error.what()));
        } catch (...) {
            report_failure("", 0, "необработанное исключение неизвестного типа");
        }

        if (failure_counter() == failures_before) {
            std::cout << "[ OK ]   " << test.suite << '.' << test.name << '\n';
        } else {
            ++failed_tests;
            std::cout << "[ FAIL ] " << test.suite << '.' << test.name << '\n';
        }
    }

    std::cout << "\nВсего проверок: " << check_counter() << '\n';
    std::cout << "Тестов: " << registry().size() << ", провалено: " << failed_tests << '\n';

    if (failed_tests == 0) {
        std::cout << "РЕЗУЛЬТАТ: все тесты пройдены.\n";
        return 0;
    }

    std::cout << "РЕЗУЛЬТАТ: есть проваленные тесты.\n";
    return 1;
}

}  // namespace test_framework

#define TEST_CASE(suite, name)                                                                     \
    static void suite##_##name##_test_function();                                                  \
    static ::test_framework::Registrar suite##_##name##_registrar(#suite, #name,                   \
                                                                  &suite##_##name##_test_function); \
    static void suite##_##name##_test_function()

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        ++::test_framework::check_counter();                                                       \
        if (!(condition)) {                                                                        \
            ::test_framework::report_failure(__FILE__, __LINE__, "CHECK(" #condition ")");         \
        }                                                                                          \
    } while (false)

#define CHECK_TRUE(condition) CHECK(condition)
#define CHECK_FALSE(condition) CHECK(!(condition))

#define CHECK_EQ(actual, expected)                                                                 \
    do {                                                                                           \
        ++::test_framework::check_counter();                                                       \
        const auto& tf_actual = (actual);                                                          \
        const auto& tf_expected = (expected);                                                      \
        if (!(tf_actual == tf_expected)) {                                                         \
            ::test_framework::report_failure(                                                      \
                __FILE__, __LINE__,                                                                \
                std::string("CHECK_EQ(" #actual ", " #expected ") не выполнено: ") +               \
                    "получено [" + ::test_framework::describe(tf_actual) + "], ожидалось [" +     \
                    ::test_framework::describe(tf_expected) + ']');                                \
        }                                                                                          \
    } while (false)

#define CHECK_NE(actual, unexpected)                                                               \
    do {                                                                                           \
        ++::test_framework::check_counter();                                                       \
        const auto& tf_actual = (actual);                                                          \
        const auto& tf_unexpected = (unexpected);                                                  \
        if (tf_actual == tf_unexpected) {                                                          \
            ::test_framework::report_failure(                                                      \
                __FILE__, __LINE__,                                                                \
                std::string("CHECK_NE(" #actual ", " #unexpected ") не выполнено: оба значения ") + \
                    "равны [" + ::test_framework::describe(tf_actual) + ']');                      \
        }                                                                                          \
    } while (false)

#define CHECK_THROW(expression, exception_type)                                                    \
    do {                                                                                           \
        ++::test_framework::check_counter();                                                       \
        bool tf_caught = false;                                                                    \
        try {                                                                                      \
            (void)(expression);                                                                    \
        } catch (const exception_type&) {                                                          \
            tf_caught = true;                                                                      \
        } catch (...) {                                                                            \
        }                                                                                          \
        if (!tf_caught) {                                                                          \
            ::test_framework::report_failure(                                                      \
                __FILE__, __LINE__,                                                                \
                "CHECK_THROW(" #expression ", " #exception_type ") не выполнено");                 \
        }                                                                                          \
    } while (false)

#define CHECK_NO_THROW(expression)                                                                 \
    do {                                                                                           \
        ++::test_framework::check_counter();                                                       \
        try {                                                                                      \
            (void)(expression);                                                                    \
        } catch (const std::exception& tf_error) {                                                 \
            ::test_framework::report_failure(                                                      \
                __FILE__, __LINE__,                                                                \
                "CHECK_NO_THROW(" #expression ") выбросило исключение: " +                         \
                    std::string(tf_error.what()));                                                 \
        } catch (...) {                                                                            \
            ::test_framework::report_failure(__FILE__, __LINE__,                                   \
                                             "CHECK_NO_THROW(" #expression ") выбросило "          \
                                             "исключение неизвестного типа");                      \
        }                                                                                          \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                                                    \
    do {                                                                                           \
        ++::test_framework::check_counter();                                                       \
        const double tf_actual = static_cast<double>(actual);                                      \
        const double tf_expected = static_cast<double>(expected);                                  \
        const double tf_tolerance = static_cast<double>(tolerance);                                \
        const double tf_difference = (tf_actual > tf_expected) ? (tf_actual - tf_expected)         \
                                                               : (tf_expected - tf_actual);        \
        if (!(tf_difference <= tf_tolerance)) {                                                    \
            ::test_framework::report_failure(                                                      \
                __FILE__, __LINE__,                                                                \
                std::string("CHECK_NEAR(" #actual ", " #expected ", " #tolerance ") не выполнено: ") + \
                    "получено [" + ::test_framework::describe(tf_actual) + "], ожидалось [" +     \
                    ::test_framework::describe(tf_expected) + ']');                                \
        }                                                                                          \
    } while (false)
