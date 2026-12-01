#include "lab4/demo_types.hpp"
#include "lab4/sorting.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <functional>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

std::vector<int> random_ints(std::size_t count) {
    std::mt19937 generator(20241201u);
    std::uniform_int_distribution<int> distribution(-100, 100);

    std::vector<int> values;
    values.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        values.push_back(distribution(generator));
    }
    return values;
}

bool ascending_int(int lhs, int rhs) {
    return lhs < rhs;
}

std::vector<double> random_doubles(std::size_t count) {
    std::mt19937 generator(42u);
    std::uniform_real_distribution<double> distribution(-10.0, 10.0);

    std::vector<double> values;
    values.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        values.push_back(distribution(generator));
    }
    return values;
}

}  // namespace

// ============================================================================
// Пузырьковая сортировка.
// ============================================================================
TEST_CASE(Sorting, BubbleSortEmptyVector) {
    std::vector<int> values;
    lab4::bubble_sort(values);
    CHECK(values.empty());
}

TEST_CASE(Sorting, BubbleSortSingleElement) {
    std::vector<int> values{7};
    lab4::bubble_sort(values);
    CHECK_EQ(values.size(), std::size_t{1});
    CHECK_EQ(values[0], 7);
}

TEST_CASE(Sorting, BubbleSortAlreadySorted) {
    std::vector<int> values{1, 2, 3, 4, 5};
    lab4::bubble_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
}

TEST_CASE(Sorting, BubbleSortReverseOrder) {
    std::vector<int> values{9, 7, 5, 3, 1};
    lab4::bubble_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
    CHECK_EQ(values.front(), 1);
    CHECK_EQ(values.back(), 9);
}

TEST_CASE(Sorting, BubbleSortDuplicatesAndNegatives) {
    std::vector<int> values{4, -1, 4, 0, -1, 7, 0};
    lab4::bubble_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
    CHECK_EQ(values.front(), -1);
    CHECK_EQ(values.back(), 7);
}

TEST_CASE(Sorting, BubbleSortCArray) {
    int values[] = {5, 3, 8, 1, 2};
    lab4::bubble_sort(values);
    CHECK(std::is_sorted(values, values + 5));
}

TEST_CASE(Sorting, BubbleSortCArrayWithComparator) {
    int values[] = {5, 3, 8, 1, 2};
    lab4::bubble_sort(values, std::greater<int>());
    CHECK(std::is_sorted(values, values + 5, std::greater<int>()));
}

TEST_CASE(Sorting, BubbleSortCArrayIteratorRangeIsNotAmbiguous) {
    int values[] = {5, 3, 8, 1, 2};
    lab4::bubble_sort(values, values + 5);
    CHECK(std::is_sorted(values, values + 5));
}

TEST_CASE(Sorting, BubbleSortCArrayWithFunctionPointerComparator) {
    int values[] = {5, 3, 8, 1, 2};
    lab4::bubble_sort(values, &ascending_int);
    CHECK(std::is_sorted(values, values + 5));
}

TEST_CASE(Sorting, BubbleSortVectorWithComparator) {
    std::vector<int> values{1, 5, 2, 4, 3};
    lab4::bubble_sort(values, std::greater<int>());
    CHECK(std::is_sorted(values.begin(), values.end(), std::greater<int>()));
}

TEST_CASE(Sorting, BubbleSortIteratorRange) {
    std::vector<int> values{100, 5, 4, 3, 2, 1, -100};
    lab4::bubble_sort(values.begin() + 1, values.end() - 1);
    CHECK_EQ(values.front(), 100);
    CHECK_EQ(values.back(), -100);
    CHECK(std::is_sorted(values.begin() + 1, values.end() - 1));
}

TEST_CASE(Sorting, BubbleSortStrings) {
    std::vector<std::string> values{"яблоко", "банан", "вишня", "абрикос", "банан"};
    lab4::bubble_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
    CHECK_EQ(values.front(), std::string("абрикос"));
}

TEST_CASE(Sorting, BubbleSortDoubles) {
    std::vector<double> values = random_doubles(200);
    std::vector<double> expected = values;
    std::sort(expected.begin(), expected.end());

    lab4::bubble_sort(values);
    CHECK(values == expected);
}

TEST_CASE(Sorting, BubbleSortStudentsArrayDefaultOrder) {
    lab4::Student students[] = {
        lab4::Student("Анна", 2, 4.7),
        lab4::Student("Борис", 1, 3.9),
        lab4::Student("Виктор", 3, 4.95),
        lab4::Student("Галина", 2, 4.1),
    };

    lab4::bubble_sort(students);

    CHECK_EQ(students[0].name(), std::string("Борис"));
    CHECK_EQ(students[1].name(), std::string("Галина"));
    CHECK_EQ(students[2].name(), std::string("Анна"));
    CHECK_EQ(students[3].name(), std::string("Виктор"));
}

TEST_CASE(Sorting, BubbleSortStudentsVectorCustomComparator) {
    std::vector<lab4::Student> students{
        lab4::Student("Анна", 2, 4.7),
        lab4::Student("Борис", 1, 3.9),
        lab4::Student("Виктор", 3, 4.95),
        lab4::Student("Галина", 2, 4.1),
    };

    lab4::bubble_sort(students, [](const lab4::Student& lhs, const lab4::Student& rhs) {
        return lhs.name() < rhs.name();
    });

    CHECK_EQ(students[0].name(), std::string("Анна"));
    CHECK_EQ(students[1].name(), std::string("Борис"));
    CHECK_EQ(students[2].name(), std::string("Виктор"));
    CHECK_EQ(students[3].name(), std::string("Галина"));
}

TEST_CASE(Sorting, BubbleSortStability) {
    std::vector<std::pair<int, int>> values{
        {3, 0}, {1, 1}, {3, 2}, {2, 3}, {1, 4}, {3, 5}, {2, 6},
    };

    lab4::bubble_sort(values, [](const auto& lhs, const auto& rhs) {
        return lhs.first < rhs.first;
    });

    const std::vector<std::pair<int, int>> expected{
        {1, 1}, {1, 4}, {2, 3}, {2, 6}, {3, 0}, {3, 2}, {3, 5},
    };
    CHECK(values == expected);
}

TEST_CASE(Sorting, BubbleSortLargeRandomAgainstStdSort) {
    std::vector<int> values = random_ints(500);
    std::vector<int> expected = values;
    std::sort(expected.begin(), expected.end());

    lab4::bubble_sort(values);
    CHECK(values == expected);
}

// ============================================================================
// Сортировка терпением (patience sorting).
// ============================================================================
TEST_CASE(Sorting, PatienceSortEmptyVector) {
    std::vector<int> values;
    lab4::patience_sort(values);
    CHECK(values.empty());
}

TEST_CASE(Sorting, PatienceSortSingleElement) {
    std::vector<int> values{42};
    lab4::patience_sort(values);
    CHECK_EQ(values.size(), std::size_t{1});
    CHECK_EQ(values[0], 42);
}

TEST_CASE(Sorting, PatienceSortAlreadySorted) {
    std::vector<int> values{1, 2, 3, 4, 5};
    lab4::patience_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
}

TEST_CASE(Sorting, PatienceSortReverseOrder) {
    std::vector<int> values{9, 7, 5, 3, 1};
    lab4::patience_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
    CHECK_EQ(values.front(), 1);
    CHECK_EQ(values.back(), 9);
}

TEST_CASE(Sorting, PatienceSortDuplicatesAndNegatives) {
    std::vector<int> values{4, -1, 4, 0, -1, 7, 0};
    lab4::patience_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
    CHECK_EQ(values.front(), -1);
    CHECK_EQ(values.back(), 7);
}

TEST_CASE(Sorting, PatienceSortCArray) {
    int values[] = {5, 3, 8, 1, 2};
    lab4::patience_sort(values);
    CHECK(std::is_sorted(values, values + 5));
}

TEST_CASE(Sorting, PatienceSortCArrayWithComparator) {
    int values[] = {5, 3, 8, 1, 2};
    lab4::patience_sort(values, std::greater<int>());
    CHECK(std::is_sorted(values, values + 5, std::greater<int>()));
}

TEST_CASE(Sorting, PatienceSortCArrayIteratorRangeIsNotAmbiguous) {
    int values[] = {5, 3, 8, 1, 2};
    lab4::patience_sort(values, values + 5);
    CHECK(std::is_sorted(values, values + 5));
}

TEST_CASE(Sorting, PatienceSortCArrayWithFunctionPointerComparator) {
    int values[] = {5, 3, 8, 1, 2};
    lab4::patience_sort(values, &ascending_int);
    CHECK(std::is_sorted(values, values + 5));
}

TEST_CASE(Sorting, PatienceSortVectorWithComparator) {
    std::vector<int> values{1, 5, 2, 4, 3};
    lab4::patience_sort(values, std::greater<int>());
    CHECK(std::is_sorted(values.begin(), values.end(), std::greater<int>()));
}

TEST_CASE(Sorting, PatienceSortIteratorRange) {
    std::vector<int> values{100, 5, 4, 3, 2, 1, -100};
    lab4::patience_sort(values.begin() + 1, values.end() - 1);
    CHECK_EQ(values.front(), 100);
    CHECK_EQ(values.back(), -100);
    CHECK(std::is_sorted(values.begin() + 1, values.end() - 1));
}

TEST_CASE(Sorting, PatienceSortStrings) {
    std::vector<std::string> values{"яблоко", "банан", "вишня", "абрикос", "банан"};
    lab4::patience_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
    CHECK_EQ(values.front(), std::string("абрикос"));
}

TEST_CASE(Sorting, PatienceSortDoubles) {
    std::vector<double> values = random_doubles(200);
    std::vector<double> expected = values;
    std::sort(expected.begin(), expected.end());

    lab4::patience_sort(values);
    CHECK(values == expected);
}

TEST_CASE(Sorting, PatienceSortStudentsArrayDefaultOrder) {
    lab4::Student students[] = {
        lab4::Student("Анна", 2, 4.7),
        lab4::Student("Борис", 1, 3.9),
        lab4::Student("Виктор", 3, 4.95),
        lab4::Student("Галина", 2, 4.1),
    };

    lab4::patience_sort(students);

    CHECK_EQ(students[0].name(), std::string("Борис"));
    CHECK_EQ(students[1].name(), std::string("Галина"));
    CHECK_EQ(students[2].name(), std::string("Анна"));
    CHECK_EQ(students[3].name(), std::string("Виктор"));
}

TEST_CASE(Sorting, PatienceSortStudentsVectorCustomComparator) {
    std::vector<lab4::Student> students{
        lab4::Student("Анна", 2, 4.7),
        lab4::Student("Борис", 1, 3.9),
        lab4::Student("Виктор", 3, 4.95),
        lab4::Student("Галина", 2, 4.1),
    };

    lab4::patience_sort(students, [](const lab4::Student& lhs, const lab4::Student& rhs) {
        return lhs.group() > rhs.group();
    });

    CHECK_EQ(students.front().group(), 3);
    CHECK_EQ(students.back().group(), 1);
}

TEST_CASE(Sorting, PatienceSortStability) {
    std::vector<std::pair<int, int>> values{
        {3, 0}, {1, 1}, {3, 2}, {2, 3}, {1, 4}, {3, 5}, {2, 6},
    };

    lab4::patience_sort(values, [](const auto& lhs, const auto& rhs) {
        return lhs.first < rhs.first;
    });

    const std::vector<std::pair<int, int>> expected{
        {1, 1}, {1, 4}, {2, 3}, {2, 6}, {3, 0}, {3, 2}, {3, 5},
    };
    CHECK(values == expected);
}

TEST_CASE(Sorting, PatienceSortTrickyPilesIsStable) {
    // Значение 2 встречается в разных стопках: проверяем, что порядок
    // равных элементов сохраняется.
    std::vector<std::pair<int, int>> values{
        {3, 0}, {2, 1}, {1, 2}, {2, 3}, {1, 4}, {2, 5},
    };

    lab4::patience_sort(values, [](const auto& lhs, const auto& rhs) {
        return lhs.first < rhs.first;
    });

    const std::vector<std::pair<int, int>> expected{
        {1, 2}, {1, 4}, {2, 1}, {2, 3}, {2, 5}, {3, 0},
    };
    CHECK(values == expected);
}

TEST_CASE(Sorting, PatienceSortLargeRandomAgainstStdSort) {
    std::vector<int> values = random_ints(1000);
    std::vector<int> expected = values;
    std::sort(expected.begin(), expected.end());

    lab4::patience_sort(values);
    CHECK(values == expected);
}

TEST_CASE(Sorting, PatienceSortNegativeOnly) {
    std::vector<int> values{-3, -1, -7, -5, -2};
    lab4::patience_sort(values);
    CHECK(std::is_sorted(values.begin(), values.end()));
    CHECK_EQ(values.front(), -7);
    CHECK_EQ(values.back(), -1);
}

TEST_CASE(Sorting, BothAlgorithmsGiveSameResult) {
    const std::vector<int> source = random_ints(150);
    std::vector<int> by_bubble = source;
    std::vector<int> by_patience = source;

    lab4::bubble_sort(by_bubble);
    lab4::patience_sort(by_patience);

    CHECK(by_bubble == by_patience);
}

// ============================================================================
// Пользовательский класс Student.
// ============================================================================
TEST_CASE(DemoTypes, StudentAccessorsComparisonAndOutput) {
    lab4::Student default_student;
    CHECK_EQ(default_student.name(), std::string("Без имени"));
    CHECK_EQ(default_student.group(), 0);
    CHECK_NEAR(default_student.average_grade(), 0.0, 1e-12);

    lab4::Student student("Анна", 2, 4.5);
    CHECK_EQ(student.name(), std::string("Анна"));
    CHECK_EQ(student.group(), 2);
    CHECK_NEAR(student.average_grade(), 4.5, 1e-12);

    student.set_name("Мария");
    student.set_group(3);
    student.set_average_grade(4.8);
    CHECK_EQ(student.name(), std::string("Мария"));
    CHECK_EQ(student.group(), 3);
    CHECK_NEAR(student.average_grade(), 4.8, 1e-12);

    const lab4::Student same("Мария", 3, 4.8);
    CHECK(student == same);
    CHECK_FALSE(student != same);

    const lab4::Student other("Мария", 3, 4.9);
    CHECK(student != other);

    std::ostringstream stream;
    stream << student;
    CHECK_EQ(stream.str(), std::string("Мария (гр. 3, средний балл 4.8)"));
}
