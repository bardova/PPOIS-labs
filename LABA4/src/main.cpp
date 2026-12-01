// ============================================================================
// Лабораторная работа №4 (ППОИС), вариант 1.
// Консольное меню: демонстрация сортировок и обобщённого контейнера-графа.
//
// Используется только стандартная библиотека C++ (C++17).
// ============================================================================

#include "lab4/demo_types.hpp"
#include "lab4/graph.hpp"
#include "lab4/sorting.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

// ============================================================================
// Ввод с проверкой.
// ============================================================================
int read_int(const std::string& prompt, int minimum, int maximum) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cout << "\nВвод завершён. Выход.\n";
            std::exit(EXIT_SUCCESS);
        }

        std::istringstream stream(line);
        int value = 0;
        char extra = '\0';
        if ((stream >> value) && !(stream >> extra) && value >= minimum && value <= maximum) {
            return value;
        }
        std::cout << "Ошибка ввода: нужно целое число от " << minimum << " до " << maximum << ".\n";
    }
}

double read_double(const std::string& prompt, double minimum, double maximum) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cout << "\nВвод завершён. Выход.\n";
            std::exit(EXIT_SUCCESS);
        }

        std::istringstream stream(line);
        double value = 0.0;
        char extra = '\0';
        if ((stream >> value) && !(stream >> extra) && value >= minimum && value <= maximum) {
            return value;
        }
        std::cout << "Ошибка ввода: нужно число от " << minimum << " до " << maximum << ".\n";
    }
}

std::string read_line(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\nВвод завершён. Выход.\n";
        std::exit(EXIT_SUCCESS);
    }
    return line;
}

bool is_blank(const std::string& text) {
    return text.find_first_not_of(" \t\r\n") == std::string::npos;
}

std::string read_non_empty_line(const std::string& prompt) {
    while (true) {
        const std::string line = read_line(prompt);
        if (!is_blank(line)) {
            return line;
        }
        std::cout << "Ошибка ввода: строка не должна быть пустой.\n";
    }
}

void print_title(const std::string& title) {
    std::cout << "\n============================================================\n";
    std::cout << title << '\n';
    std::cout << "============================================================\n";
}

// ============================================================================
// Вывод последовательностей.
// ============================================================================
template <typename T>
void print_vector(const std::vector<T>& values) {
    std::cout << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i != 0) {
            std::cout << ", ";
        }
        std::cout << values[i];
    }
    std::cout << "]\n";
}

template <typename T>
void print_array(const T* values, std::size_t count) {
    std::cout << '[';
    for (std::size_t i = 0; i < count; ++i) {
        if (i != 0) {
            std::cout << ", ";
        }
        std::cout << values[i];
    }
    std::cout << "]\n";
}

// ============================================================================
// Данные для сортировки.
// ============================================================================
std::mt19937& random_engine() {
    static std::mt19937 engine(std::random_device{}());
    return engine;
}

template <typename T>
T random_value();

template <>
int random_value<int>() {
    std::uniform_int_distribution<int> distribution(-50, 50);
    return distribution(random_engine());
}

template <>
double random_value<double>() {
    std::uniform_int_distribution<int> distribution(-500, 500);
    return static_cast<double>(distribution(random_engine())) / 10.0;
}

template <>
std::string random_value<std::string>() {
    static const std::vector<std::string> words{
        "яблоко", "банан", "вишня", "абрикос", "груша", "слива", "персик", "лимон",
    };
    std::uniform_int_distribution<std::size_t> distribution(0, words.size() - 1);
    return words[distribution(random_engine())];
}

template <>
lab4::Student random_value<lab4::Student>() {
    static const std::vector<std::string> names{
        "Анна", "Борис", "Вера", "Глеб", "Дарья", "Егор", "Жанна", "Илья",
    };
    std::uniform_int_distribution<std::size_t> name_distribution(0, names.size() - 1);
    std::uniform_int_distribution<int> group_distribution(1, 4);
    std::uniform_int_distribution<int> grade_distribution(25, 50);

    return lab4::Student(names[name_distribution(random_engine())],
                         group_distribution(random_engine()),
                         static_cast<double>(grade_distribution(random_engine())) / 10.0);
}

template <typename T>
T read_value(const std::string& prompt);

template <>
int read_value<int>(const std::string& prompt) {
    return read_int(prompt, -1000000, 1000000);
}

template <>
double read_value<double>(const std::string& prompt) {
    return read_double(prompt, -1.0e9, 1.0e9);
}

template <>
std::string read_value<std::string>(const std::string& prompt) {
    return read_non_empty_line(prompt);
}

template <>
lab4::Student read_value<lab4::Student>(const std::string&) {
    const std::string name = read_non_empty_line("  имя студента: ");
    const int group = read_int("  группа: ", 1, 99);
    const double average = read_double("  средний балл (0..10): ", 0.0, 10.0);
    return lab4::Student(name, group, average);
}

template <typename T>
std::vector<T> demo_values();

template <>
std::vector<int> demo_values<int>() {
    return {42, -7, 15, 3, 0, -21, 8, 15};
}

template <>
std::vector<double> demo_values<double>() {
    return {3.14, -1.5, 2.71, 0.0, 9.8, -4.2};
}

template <>
std::vector<std::string> demo_values<std::string>() {
    return {"яблоко", "банан", "вишня", "абрикос", "груша", "банан"};
}

template <>
std::vector<lab4::Student> demo_values<lab4::Student>() {
    return {
        lab4::Student("Анна", 2, 4.7),
        lab4::Student("Борис", 1, 3.9),
        lab4::Student("Виктор", 3, 4.95),
        lab4::Student("Галина", 2, 4.1),
        lab4::Student("Дмитрий", 1, 3.2),
    };
}

template <typename T>
std::string type_name();

template <>
std::string type_name<int>() {
    return "int";
}

template <>
std::string type_name<double>() {
    return "double";
}

template <>
std::string type_name<std::string>() {
    return "std::string";
}

template <>
std::string type_name<lab4::Student>() {
    return "lab4::Student (пользовательский класс)";
}

template <typename T>
std::vector<T> build_data(int source, std::size_t count) {
    if (source == 3) {
        return demo_values<T>();
    }

    std::vector<T> result;
    result.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (source == 1) {
            result.push_back(random_value<T>());
        } else {
            std::cout << "Элемент " << (i + 1) << ":\n";
            result.push_back(read_value<T>("  значение: "));
        }
    }
    return result;
}

template <typename T>
struct DemoComparator {
    bool descending = false;

    bool operator()(const T& lhs, const T& rhs) const {
        return descending ? (rhs < lhs) : (lhs < rhs);
    }
};

template <typename T, typename Compare>
bool is_sorted_range(const T* values, std::size_t count, Compare comp) {
    for (std::size_t i = 1; i < count; ++i) {
        if (comp(values[i], values[i - 1])) {
            return false;
        }
    }
    return true;
}

enum class SortAlgorithm { Bubble, Patience };
enum class SortStorage { CArray, Vector };

template <typename T>
void run_sort_demo(const std::vector<T>& source,
                   SortAlgorithm algorithm,
                   SortStorage storage,
                   bool descending) {
    const DemoComparator<T> comparator{descending};

    std::cout << "\nТип элементов: " << type_name<T>() << '\n';
    std::cout << "Исходные данные: ";
    print_vector(source);
    std::cout << "Алгоритм: "
              << (algorithm == SortAlgorithm::Bubble ? "пузырьковая сортировка (bubble sort)"
                                                     : "сортировка терпением (patience sorting)")
              << '\n';
    std::cout << "Порядок: " << (descending ? "по убыванию" : "по возрастанию") << '\n';

    if (storage == SortStorage::CArray) {
        constexpr std::size_t capacity = 128;
        if (source.size() > capacity) {
            std::cout << "Слишком много элементов для демонстрационного C-массива.\n";
            return;
        }

        T buffer[capacity];
        std::copy(source.begin(), source.end(), buffer);

        if (algorithm == SortAlgorithm::Bubble) {
            lab4::bubble_sort(buffer, buffer + source.size(), comparator);
        } else {
            lab4::patience_sort(buffer, buffer + source.size(), comparator);
        }

        std::cout << "Результат (C-массив): ";
        print_array(buffer, source.size());
        std::cout << "Проверка упорядоченности: "
                  << (is_sorted_range(buffer, source.size(), comparator) ? "OK" : "ОШИБКА") << '\n';
    } else {
        std::vector<T> data = source;

        // Демонстрируется перегрузка для std::vector.
        if (algorithm == SortAlgorithm::Bubble) {
            lab4::bubble_sort(data, comparator);
        } else {
            lab4::patience_sort(data, comparator);
        }

        std::cout << "Результат (std::vector): ";
        print_vector(data);
        std::cout << "Проверка упорядоченности: "
                  << (is_sorted_range(data.data(), data.size(), comparator) ? "OK" : "ОШИБКА") << '\n';
    }
}

template <typename T>
void sorting_demo_for_type(SortAlgorithm algorithm) {
    const int storage_choice =
        read_int("Хранилище: 1 — C-массив, 2 — std::vector: ", 1, 2);
    const int order_choice =
        read_int("Порядок: 1 — по возрастанию, 2 — по убыванию: ", 1, 2);
    const int source_choice =
        read_int("Данные: 1 — случайные, 2 — ввести вручную, 3 — демонстрационные: ", 1, 3);

    std::size_t count = 0;
    if (source_choice == 1 || source_choice == 2) {
        count = static_cast<std::size_t>(read_int("Количество элементов (1..100): ", 1, 100));
    }

    const std::vector<T> data = build_data<T>(source_choice, count);
    run_sort_demo(data,
                  algorithm,
                  storage_choice == 1 ? SortStorage::CArray : SortStorage::Vector,
                  order_choice == 2);
}

void sorting_menu() {
    while (true) {
        print_title("Задание 1. Обобщённые сортировки (вариант 1)");
        std::cout << "1. Пузырьковая сортировка (bubble sort)\n";
        std::cout << "2. Сортировка терпением (patience sorting)\n";
        std::cout << "0. Назад в главное меню\n";

        const int choice = read_int("Выберите алгоритм: ", 0, 2);
        if (choice == 0) {
            return;
        }

        const SortAlgorithm algorithm =
            choice == 1 ? SortAlgorithm::Bubble : SortAlgorithm::Patience;

        std::cout << "\nТип данных:\n";
        std::cout << "1. int\n";
        std::cout << "2. double\n";
        std::cout << "3. std::string\n";
        std::cout << "4. lab4::Student (пользовательский класс)\n";
        const int type_choice = read_int("Выберите тип: ", 1, 4);

        switch (type_choice) {
            case 1:
                sorting_demo_for_type<int>(algorithm);
                break;
            case 2:
                sorting_demo_for_type<double>(algorithm);
                break;
            case 3:
                sorting_demo_for_type<std::string>(algorithm);
                break;
            default:
                sorting_demo_for_type<lab4::Student>(algorithm);
                break;
        }
    }
}

// ============================================================================
// Задание 2. Граф на матрице смежности.
// ============================================================================
using StringGraph = lab4::UndirectedGraph<std::string>;

StringGraph make_demo_graph() {
    StringGraph graph;
    const auto a = graph.add_vertex("A");
    const auto b = graph.add_vertex("B");
    const auto c = graph.add_vertex("C");
    const auto d = graph.add_vertex("D");
    graph.add_vertex("E");  // изолированная вершина

    graph.add_edge(a, b);
    graph.add_edge(a, c);
    graph.add_edge(b, c);
    graph.add_edge(c, d);
    return graph;
}

void show_vertices(StringGraph& graph, bool reverse) {
    if (!reverse) {
        std::cout << "  Обычные итераторы:     ";
        bool first = true;
        for (auto it = graph.begin(); it != graph.end(); ++it) {
            std::cout << (first ? "" : ", ") << *it;
            first = false;
        }
        std::cout << "\n  Константные итераторы: ";
        first = true;
        for (auto it = graph.cbegin(); it != graph.cend(); ++it) {
            std::cout << (first ? "" : ", ") << *it;
            first = false;
        }
    } else {
        std::cout << "  Обратные итераторы:           ";
        bool first = true;
        for (auto it = graph.rbegin(); it != graph.rend(); ++it) {
            std::cout << (first ? "" : ", ") << *it;
            first = false;
        }
        std::cout << "\n  Константные обратные итераторы: ";
        first = true;
        for (auto it = graph.crbegin(); it != graph.crend(); ++it) {
            std::cout << (first ? "" : ", ") << *it;
            first = false;
        }
    }
    std::cout << '\n';
}

void show_edges(StringGraph& graph, bool reverse) {
    const auto print_range = [](auto begin, auto end) {
        bool first = true;
        for (auto it = begin; it != end; ++it) {
            std::cout << (first ? "" : ", ") << '(' << *it->first << ", " << *it->second << ')';
            first = false;
        }
    };

    if (!reverse) {
        std::cout << "  Обычные итераторы:     ";
        print_range(graph.edge_begin(), graph.edge_end());
        std::cout << "\n  Константные итераторы: ";
        print_range(graph.edge_cbegin(), graph.edge_cend());
    } else {
        std::cout << "  Обратные итераторы:           ";
        print_range(graph.edge_rbegin(), graph.edge_rend());
        std::cout << "\n  Константные обратные итераторы: ";
        print_range(graph.edge_crbegin(), graph.edge_crend());
    }
    std::cout << '\n';
}

void show_incident_edges(StringGraph& graph, StringGraph::const_vertex_iterator vertex, bool reverse) {
    const auto print_range = [](auto begin, auto end) {
        bool first = true;
        for (auto it = begin; it != end; ++it) {
            std::cout << (first ? "" : ", ") << '(' << *it->first << ", " << *it->second << ')';
            first = false;
        }
    };

    if (!reverse) {
        std::cout << "  Обычные итераторы:     ";
        print_range(graph.incident_begin(vertex), graph.incident_end(vertex));
        std::cout << "\n  Константные итераторы: ";
        print_range(graph.incident_cbegin(vertex), graph.incident_cend(vertex));
    } else {
        std::cout << "  Обратные итераторы:           ";
        print_range(graph.incident_rbegin(vertex), graph.incident_rend(vertex));
        std::cout << "\n  Константные обратные итераторы: ";
        print_range(graph.incident_crbegin(vertex), graph.incident_crend(vertex));
    }
    std::cout << '\n';
}

void show_adjacent_vertices(StringGraph& graph, StringGraph::const_vertex_iterator vertex, bool reverse) {
    const auto print_range = [](auto begin, auto end) {
        bool first = true;
        for (auto it = begin; it != end; ++it) {
            std::cout << (first ? "" : ", ") << **it;
            first = false;
        }
    };

    if (!reverse) {
        std::cout << "  Обычные итераторы:     ";
        print_range(graph.adjacent_begin(vertex), graph.adjacent_end(vertex));
        std::cout << "\n  Константные итераторы: ";
        print_range(graph.adjacent_cbegin(vertex), graph.adjacent_cend(vertex));
    } else {
        std::cout << "  Обратные итераторы:           ";
        print_range(graph.adjacent_rbegin(vertex), graph.adjacent_rend(vertex));
        std::cout << "\n  Константные обратные итераторы: ";
        print_range(graph.adjacent_crbegin(vertex), graph.adjacent_crend(vertex));
    }
    std::cout << '\n';
}

void iteration_menu(StringGraph& graph) {
    while (true) {
        print_title("Перебор элементов графа");
        std::cout << "1. Вершины\n";
        std::cout << "2. Рёбра\n";
        std::cout << "3. Рёбра, инцидентные вершине\n";
        std::cout << "4. Вершины, смежные вершине\n";
        std::cout << "0. Назад\n";

        const int choice = read_int("Выберите вид перебора: ", 0, 4);
        if (choice == 0) {
            return;
        }

        const int direction = read_int("Направление: 1 — прямое, 2 — обратное: ", 1, 2);
        const bool reverse = (direction == 2);

        if (choice == 1) {
            show_vertices(graph, reverse);
            continue;
        }
        if (choice == 2) {
            show_edges(graph, reverse);
            continue;
        }

        const std::string label = read_non_empty_line("Значение вершины: ");
        const auto vertex = graph.find_vertex(label);
        if (vertex == graph.end()) {
            std::cout << "Вершина \"" << label << "\" не найдена.\n";
            continue;
        }

        if (choice == 3) {
            show_incident_edges(graph, vertex, reverse);
        } else {
            show_adjacent_vertices(graph, vertex, reverse);
        }
    }
}

void graph_comparison_demo(StringGraph& graph) {
    std::cout << "\nИсходный граф:\n  " << graph << '\n';

    StringGraph copy(graph);
    std::cout << "Копия (конструктор копирования):\n  " << copy << '\n';

    std::cout << std::boolalpha;
    std::cout << "copy == graph: " << (copy == graph) << '\n';
    std::cout << "copy != graph: " << (copy != graph) << '\n';
    std::cout << "copy <  graph: " << (copy < graph) << '\n';
    std::cout << "copy >  graph: " << (copy > graph) << '\n';
    std::cout << "copy <= graph: " << (copy <= graph) << '\n';
    std::cout << "copy >= graph: " << (copy >= graph) << '\n';

    const auto extra = copy.add_vertex("COPY");
    const auto anchor = copy.find_vertex("A");
    if (anchor != copy.end()) {
        copy.add_edge(anchor, extra);
        std::cout << "\nКопия после добавления вершины COPY и ребра A-COPY:\n  " << copy << '\n';
    } else if (!copy.empty() && copy.begin().index() != extra.index()) {
        copy.add_edge(copy.begin(), extra);
        std::cout << "\nКопия после добавления вершины COPY и ребра с первой вершиной:\n  "
                  << copy << '\n';
    } else {
        std::cout << "\nКопия после добавления вершины COPY:\n  " << copy << '\n';
    }
    std::cout << "graph < copy: " << (graph < copy) << '\n';
    std::cout << "graph == copy: " << (graph == copy) << '\n';

    StringGraph assigned;
    assigned = graph;
    std::cout << "\nПрисваивание копированием: assigned == graph -> " << (assigned == graph) << '\n';

    StringGraph& alias = assigned;
    assigned = alias;  // самоприсваивание
    std::cout << "После самоприсваивания: assigned == graph -> " << (assigned == graph) << '\n';
    std::cout << std::noboolalpha;
}

void check_menu(StringGraph& graph) {
    const int choice = read_int("Что проверить: 1 — вершину, 2 — ребро: ", 1, 2);

    if (choice == 1) {
        const std::string label = read_non_empty_line("Значение вершины: ");
        std::cout << "Вершина \"" << label << "\" "
                  << (graph.contains_vertex(label) ? "присутствует" : "отсутствует") << " в графе.\n";
        return;
    }

    const std::string first_label = read_non_empty_line("Первая вершина: ");
    const std::string second_label = read_non_empty_line("Вторая вершина: ");
    const auto first = graph.find_vertex(first_label);
    const auto second = graph.find_vertex(second_label);

    if (first == graph.end() || second == graph.end()) {
        std::cout << "Одна из вершин не найдена.\n";
        return;
    }

    std::cout << "Ребро (" << first_label << ", " << second_label << ") "
              << (graph.contains_edge(first, second) ? "присутствует" : "отсутствует") << " в графе.\n";
}

void degree_menu(StringGraph& graph) {
    const int choice = read_int("Что исследовать: 1 — вершину, 2 — ребро: ", 1, 2);

    if (choice == 1) {
        const std::string label = read_non_empty_line("Значение вершины: ");
        const auto vertex = graph.find_vertex(label);
        if (vertex == graph.end()) {
            std::cout << "Вершина не найдена.\n";
            return;
        }
        std::cout << "Степень вершины \"" << label << "\": " << graph.degree(vertex) << '\n';

        std::cout << "Степени всех вершин:\n";
        for (auto it = graph.begin(); it != graph.end(); ++it) {
            std::cout << "  " << *it << " -> " << graph.degree(it) << '\n';
        }
        return;
    }

    const std::string first_label = read_non_empty_line("Первая вершина: ");
    const std::string second_label = read_non_empty_line("Вторая вершина: ");
    const auto first = graph.find_vertex(first_label);
    const auto second = graph.find_vertex(second_label);
    if (first == graph.end() || second == graph.end()) {
        std::cout << "Одна из вершин не найдена.\n";
        return;
    }

    try {
        const auto edge = graph.find_edge(first, second);
        if (edge == graph.edge_end()) {
            std::cout << "Ребро не найдено.\n";
            return;
        }
        std::cout << "Степень ребра (" << first_label << ", " << second_label
                  << "): " << graph.edge_degree(edge) << '\n';
    } catch (const lab4::GraphException& error) {
        std::cout << "Ошибка: " << error.what() << '\n';
    }
}

void graph_menu() {
    StringGraph graph = make_demo_graph();

    while (true) {
        print_title("Задание 2. Неориентированный граф (матрица смежности)");
        std::cout << "Текущий граф:\n  " << graph << "\n\n";
        std::cout << "Вершин: " << graph.vertex_count() << ", рёбер: " << graph.edge_count() << "\n";
        std::cout << "1. Добавить вершину\n";
        std::cout << "2. Добавить ребро\n";
        std::cout << "3. Удалить вершину\n";
        std::cout << "4. Удалить ребро\n";
        std::cout << "5. Проверить наличие вершины или ребра\n";
        std::cout << "6. Степени вершины и ребра\n";
        std::cout << "7. Перебор элементов итераторами\n";
        std::cout << "8. Копирование, присваивание и сравнение\n";
        std::cout << "9. Очистить граф\n";
        std::cout << "10. Восстановить демонстрационный граф\n";
        std::cout << "0. Назад в главное меню\n";

        const int choice = read_int("Выберите действие: ", 0, 10);
        if (choice == 0) {
            return;
        }

        try {
            switch (choice) {
                case 1: {
                    const std::string label = read_non_empty_line("Значение новой вершины: ");
                    if (graph.contains_vertex(label)) {
                        std::cout << "Примечание: вершина с таким значением уже есть; "
                                     "будет добавлена ещё одна.\n";
                    }
                    const auto vertex = graph.add_vertex(label);
                    std::cout << "Вершина добавлена (индекс " << vertex.index() << ").\n";
                    break;
                }
                case 2: {
                    const std::string first_label = read_non_empty_line("Первая вершина: ");
                    const std::string second_label = read_non_empty_line("Вторая вершина: ");
                    const auto first = graph.find_vertex(first_label);
                    const auto second = graph.find_vertex(second_label);
                    if (first == graph.end() || second == graph.end()) {
                        std::cout << "Ошибка: одна из вершин не найдена.\n";
                        break;
                    }
                    graph.add_edge(first, second);
                    std::cout << "Ребро добавлено.\n";
                    break;
                }
                case 3: {
                    const std::string label = read_non_empty_line("Значение удаляемой вершины: ");
                    const auto vertex = graph.find_vertex(label);
                    if (vertex == graph.end()) {
                        std::cout << "Ошибка: вершина не найдена.\n";
                        break;
                    }
                    graph.remove_vertex(vertex);
                    std::cout << "Вершина \"" << label << "\" и все инцидентные рёбра удалены.\n";
                    break;
                }
                case 4: {
                    const std::string first_label = read_non_empty_line("Первая вершина: ");
                    const std::string second_label = read_non_empty_line("Вторая вершина: ");
                    const auto first = graph.find_vertex(first_label);
                    const auto second = graph.find_vertex(second_label);
                    if (first == graph.end() || second == graph.end()) {
                        std::cout << "Ошибка: одна из вершин не найдена.\n";
                        break;
                    }
                    graph.remove_edge(first, second);
                    std::cout << "Ребро удалено.\n";
                    break;
                }
                case 5:
                    check_menu(graph);
                    break;
                case 6:
                    degree_menu(graph);
                    break;
                case 7:
                    iteration_menu(graph);
                    break;
                case 8:
                    graph_comparison_demo(graph);
                    break;
                case 9: {
                    const int confirmation = read_int("Очистить граф? 1 — да, 2 — нет: ", 1, 2);
                    if (confirmation == 1) {
                        graph.clear();
                        std::cout << "Граф очищен.\n";
                    }
                    break;
                }
                case 10:
                    graph = make_demo_graph();
                    std::cout << "Демонстрационный граф восстановлен.\n";
                    break;
                default:
                    break;
            }
        } catch (const lab4::GraphException& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

}  // namespace

// ============================================================================
// Главное меню.
// ============================================================================
int main() {
    std::cout << "Лабораторная работа №4 (ППОИС), вариант 1.\n";
    std::cout << "Задание 1: bubble sort + patience sorting.\n";
    std::cout << "Задание 2: неориентированный граф на матрице смежности.\n";

    while (true) {
        print_title("Главное меню");
        std::cout << "1. Сортировка (задание 1)\n";
        std::cout << "2. Граф (задание 2)\n";
        std::cout << "0. Выход\n";

        const int choice = read_int("Выберите пункт: ", 0, 2);
        if (choice == 0) {
            std::cout << "До свидания.\n";
            return 0;
        }

        if (choice == 1) {
            sorting_menu();
        } else {
            graph_menu();
        }
    }
}
