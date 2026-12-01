#pragma once
#include <ostream>
#include <string>
#include <tuple>
#include <utility>

namespace lab4 {

class Student {
public:
    Student() = default;

    Student(std::string name, int group, double average_grade)
        : name_(std::move(name)),
          group_(group),
          average_grade_(average_grade) {}

    const std::string& name() const noexcept { return name_; }
    int group() const noexcept { return group_; }
    double average_grade() const noexcept { return average_grade_; }

    void set_name(const std::string& name) { name_ = name; }
    void set_group(int group) { group_ = group; }
    void set_average_grade(double average_grade) { average_grade_ = average_grade; }

    // Естественный порядок: по среднему баллу, затем по имени, затем по группе.
    friend bool operator<(const Student& lhs, const Student& rhs) {
        return std::tie(lhs.average_grade_, lhs.name_, lhs.group_) <
               std::tie(rhs.average_grade_, rhs.name_, rhs.group_);
    }

    friend bool operator==(const Student& lhs, const Student& rhs) {
        return std::tie(lhs.average_grade_, lhs.name_, lhs.group_) ==
               std::tie(rhs.average_grade_, rhs.name_, rhs.group_);
    }

    friend bool operator!=(const Student& lhs, const Student& rhs) {
        return !(lhs == rhs);
    }

    friend std::ostream& operator<<(std::ostream& os, const Student& student) {
        os << student.name_ << " (гр. " << student.group_ << ", средний балл "
           << student.average_grade_ << ')';
        return os;
    }

private:
    std::string name_ = "Без имени";
    int group_ = 0;
    double average_grade_ = 0.0;
};

}  // namespace lab4
