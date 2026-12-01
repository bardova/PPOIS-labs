#pragma once

// ============================================================================
// Лабораторная работа №4, задание 2, вариант 2.1.1.
// Обобщённый контейнер: НЕОРИЕНТИРОВАННЫЙ ГРАФ на матрице смежности.
//
// Внутреннее представление (std::vector вершин + квадратная матрица
// смежности) полностью скрыто. Наружу доступны только методы и итераторы.
//
// Контейнер поддерживает:
//   * добавление/удаление вершин и рёбер;
//   * проверку наличия вершины/ребра, количество вершин и рёбер;
//   * степень вершины и степень ребра;
//   * двунаправленные итераторы вершин, рёбер, рёбер, инцидентных вершине,
//     и вершин, смежных вершине (обычные, константные и обратные);
//   * удаление вершины и ребра по итератору;
//   * копирование, присваивание, очистку, сравнение и вывод в поток.
//
// Граф простой: петли и кратные рёбра запрещены (при попытке добавить
// выбрасывается исключение). Значения вершин могут повторяться.
// ============================================================================

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace lab4 {

// ----------------------------------------------------------------------------
// Иерархия исключений контейнера.
// ----------------------------------------------------------------------------
class GraphException : public std::runtime_error {
public:
    explicit GraphException(const std::string& message) : std::runtime_error(message) {}
};

class InvalidIteratorException : public GraphException {
public:
    explicit InvalidIteratorException(const std::string& message = "итератор не принадлежит этому графу")
        : GraphException(message) {}
};

class VertexNotFoundException : public GraphException {
public:
    explicit VertexNotFoundException(const std::string& message = "вершина не найдена")
        : GraphException(message) {}
};

class EdgeNotFoundException : public GraphException {
public:
    explicit EdgeNotFoundException(const std::string& message = "ребро не найдено")
        : GraphException(message) {}
};

class LoopNotAllowedException : public GraphException {
public:
    explicit LoopNotAllowedException(const std::string& message = "петли в графе запрещены")
        : GraphException(message) {}
};

class DuplicateEdgeException : public GraphException {
public:
    explicit DuplicateEdgeException(const std::string& message = "ребро уже существует")
        : GraphException(message) {}
};

// ----------------------------------------------------------------------------
// Обратный итератор. Отличается от std::reverse_iterator тем, что корректно
// поддерживает operator-> для итераторов, разыменование которых возвращает
// значение-прокси (итераторы рёбер и смежных вершин): значение кэшируется
// внутри самого обратного итератора.
// ----------------------------------------------------------------------------
template <typename Iterator>
class basic_reverse_iterator {
public:
    using iterator_type = Iterator;
    using iterator_category = typename std::iterator_traits<Iterator>::iterator_category;
    using value_type = typename std::iterator_traits<Iterator>::value_type;
    using difference_type = typename std::iterator_traits<Iterator>::difference_type;
    using pointer = typename std::iterator_traits<Iterator>::pointer;
    using reference = typename std::iterator_traits<Iterator>::reference;

    basic_reverse_iterator() = default;

    explicit basic_reverse_iterator(Iterator iterator) : current_(iterator) {}

    template <typename Other>
    basic_reverse_iterator(const basic_reverse_iterator<Other>& other) : current_(other.base()) {}

    Iterator base() const { return current_; }

    reference operator*() const {
        Iterator copy = current_;
        --copy;
        return *copy;
    }

    pointer operator->() const {
        if constexpr (std::is_reference<reference>::value) {
            return std::addressof(operator*());
        } else {
            cache_.emplace(operator*());
            return std::addressof(*cache_);
        }
    }

    basic_reverse_iterator& operator++() {
        --current_;
        return *this;
    }

    basic_reverse_iterator operator++(int) {
        basic_reverse_iterator copy(*this);
        --current_;
        return copy;
    }

    basic_reverse_iterator& operator--() {
        ++current_;
        return *this;
    }

    basic_reverse_iterator operator--(int) {
        basic_reverse_iterator copy(*this);
        ++current_;
        return copy;
    }

    template <typename Other>
    bool operator==(const basic_reverse_iterator<Other>& other) const {
        return current_ == other.base();
    }

    template <typename Other>
    bool operator!=(const basic_reverse_iterator<Other>& other) const {
        return !(*this == other);
    }

private:
    Iterator current_{};
    mutable std::optional<value_type> cache_;
};

// ----------------------------------------------------------------------------
// Шаблон класса UndirectedGraph<T>.
// ----------------------------------------------------------------------------
template <typename T>
class UndirectedGraph {
public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;

    // ========================================================================
    // Итератор вершин.
    // ========================================================================
    template <bool IsConst>
    class basic_vertex_iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = typename std::conditional<IsConst, const T*, T*>::type;
        using reference = typename std::conditional<IsConst, const T&, T&>::type;
        using graph_type = typename std::conditional<IsConst, const UndirectedGraph, UndirectedGraph>::type;

        basic_vertex_iterator() noexcept = default;

        basic_vertex_iterator(graph_type* graph, size_type index) noexcept
            : graph_(graph), index_(index) {}

        template <bool B = IsConst, typename std::enable_if<B, int>::type = 0>
        basic_vertex_iterator(const basic_vertex_iterator<false>& other) noexcept
            : graph_(other.container()), index_(other.index()) {}

        reference operator*() const {
            check_dereferenceable();
            return graph_->vertices_[index_];
        }

        pointer operator->() const { return std::addressof(**this); }

        basic_vertex_iterator& operator++() {
            check_incrementable();
            ++index_;
            return *this;
        }

        basic_vertex_iterator operator++(int) {
            basic_vertex_iterator copy(*this);
            ++(*this);
            return copy;
        }

        basic_vertex_iterator& operator--() {
            if (graph_ == nullptr || index_ == 0) {
                throw std::out_of_range("UndirectedGraph::vertex_iterator: уменьшение невозможно");
            }
            --index_;
            return *this;
        }

        basic_vertex_iterator operator--(int) {
            basic_vertex_iterator copy(*this);
            --(*this);
            return copy;
        }

        template <bool Other>
        bool operator==(const basic_vertex_iterator<Other>& other) const noexcept {
            return graph_ == other.container() && index_ == other.index();
        }

        template <bool Other>
        bool operator!=(const basic_vertex_iterator<Other>& other) const noexcept {
            return !(*this == other);
        }

        graph_type* container() const noexcept { return graph_; }
        size_type index() const noexcept { return index_; }

    private:
        void check_dereferenceable() const {
            if (graph_ == nullptr || index_ >= graph_->vertices_.size()) {
                throw std::out_of_range("UndirectedGraph::vertex_iterator: разыменование недопустимого итератора");
            }
        }

        void check_incrementable() const {
            if (graph_ == nullptr || index_ >= graph_->vertices_.size()) {
                throw std::out_of_range("UndirectedGraph::vertex_iterator: инкремент недопустимого итератора");
            }
        }

        graph_type* graph_ = nullptr;
        size_type index_ = 0;
    };

    // ========================================================================
    // Итератор рёбер. Разыменование даёт std::pair из двух итераторов
    // на вершины — концы ребра (первая вершина имеет меньший индекс).
    // ========================================================================
    template <bool IsConst>
    class basic_edge_iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using vertex_iterator_type = basic_vertex_iterator<IsConst>;
        using value_type = std::pair<vertex_iterator_type, vertex_iterator_type>;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = value_type;
        using graph_type = typename std::conditional<IsConst, const UndirectedGraph, UndirectedGraph>::type;

        basic_edge_iterator() noexcept = default;

        basic_edge_iterator(graph_type* graph, size_type position)
            : graph_(graph), position_(position) {
            if (graph_ == nullptr) {
                position_ = 0;
                return;
            }
            const size_type total = graph_->total_positions();
            if (position_ > total) {
                position_ = total;
            }
            if (position_ < total) {
                seek_forward();
            }
        }

        template <bool B = IsConst, typename std::enable_if<B, int>::type = 0>
        basic_edge_iterator(const basic_edge_iterator<false>& other) noexcept
            : graph_(other.container()), position_(other.position()) {}

        value_type operator*() const {
            const std::pair<size_type, size_type> ends = endpoints();
            return value_type(vertex_iterator_type(graph_, ends.first),
                              vertex_iterator_type(graph_, ends.second));
        }

        pointer operator->() const {
            cache_ = **this;
            return std::addressof(cache_);
        }

        basic_edge_iterator& operator++() {
            if (graph_ == nullptr) {
                throw std::out_of_range("UndirectedGraph::edge_iterator: итератор не связан с графом");
            }
            if (position_ >= graph_->total_positions()) {
                throw std::out_of_range("UndirectedGraph::edge_iterator: инкремент end-итератора");
            }
            ++position_;
            seek_forward();
            return *this;
        }

        basic_edge_iterator operator++(int) {
            basic_edge_iterator copy(*this);
            ++(*this);
            return copy;
        }

        basic_edge_iterator& operator--() {
            if (graph_ == nullptr) {
                throw std::out_of_range("UndirectedGraph::edge_iterator: итератор не связан с графом");
            }
            const size_type total = graph_->total_positions();
            if (position_ == 0 || total == 0) {
                throw std::out_of_range("UndirectedGraph::edge_iterator: уменьшение невозможно");
            }

            size_type candidate = (position_ >= total) ? total - 1 : position_ - 1;
            while (true) {
                const std::pair<size_type, size_type> ends = graph_->edge_vertices(candidate);
                if (graph_->adjacency_[ends.first][ends.second] != 0) {
                    position_ = candidate;
                    return *this;
                }
                if (candidate == 0) {
                    throw std::out_of_range("UndirectedGraph::edge_iterator: уменьшение невозможно");
                }
                --candidate;
            }
        }

        basic_edge_iterator operator--(int) {
            basic_edge_iterator copy(*this);
            --(*this);
            return copy;
        }

        template <bool Other>
        bool operator==(const basic_edge_iterator<Other>& other) const noexcept {
            return graph_ == other.container() && position_ == other.position();
        }

        template <bool Other>
        bool operator!=(const basic_edge_iterator<Other>& other) const noexcept {
            return !(*this == other);
        }

        graph_type* container() const noexcept { return graph_; }
        size_type position() const noexcept { return position_; }
        size_type source_index() const { return endpoints().first; }
        size_type target_index() const { return endpoints().second; }

        vertex_iterator_type source() const {
            return vertex_iterator_type(graph_, source_index());
        }

        vertex_iterator_type target() const {
            return vertex_iterator_type(graph_, target_index());
        }

    private:
        void ensure_dereferenceable() const {
            if (graph_ == nullptr || position_ >= graph_->total_positions()) {
                throw std::out_of_range("UndirectedGraph::edge_iterator: разыменование недопустимого итератора");
            }
            const std::pair<size_type, size_type> ends = graph_->edge_vertices(position_);
            if (graph_->adjacency_[ends.first][ends.second] == 0) {
                throw std::out_of_range("UndirectedGraph::edge_iterator: итератор не указывает на ребро");
            }
        }

        std::pair<size_type, size_type> endpoints() const {
            ensure_dereferenceable();
            return graph_->edge_vertices(position_);
        }

        void seek_forward() {
            const size_type total = graph_->total_positions();
            while (position_ < total) {
                const std::pair<size_type, size_type> ends = graph_->edge_vertices(position_);
                if (graph_->adjacency_[ends.first][ends.second] != 0) {
                    return;
                }
                ++position_;
            }
            position_ = total;
        }

        graph_type* graph_ = nullptr;
        size_type position_ = 0;
        mutable value_type cache_{};
    };

    // ========================================================================
    // Итератор рёбер, инцидентных заданной вершине.
    // Разыменование даёт пару (фиксированная вершина, смежная вершина).
    // ========================================================================
    template <bool IsConst>
    class basic_incident_edge_iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using vertex_iterator_type = basic_vertex_iterator<IsConst>;
        using value_type = std::pair<vertex_iterator_type, vertex_iterator_type>;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = value_type;
        using graph_type = typename std::conditional<IsConst, const UndirectedGraph, UndirectedGraph>::type;

        basic_incident_edge_iterator() noexcept = default;

        basic_incident_edge_iterator(graph_type* graph, size_type vertex)
            : graph_(graph), vertex_(vertex) {
            if (graph_ == nullptr) {
                return;
            }
            if (vertex_ >= graph_->vertices_.size()) {
                throw std::out_of_range("UndirectedGraph::incident_edge_iterator: вершина не существует");
            }
            seek_forward();
        }

        static basic_incident_edge_iterator make_end(graph_type* graph, size_type vertex) noexcept {
            basic_incident_edge_iterator result;
            result.graph_ = graph;
            result.vertex_ = vertex;
            result.current_ = (graph != nullptr) ? graph->vertices_.size() : 0;
            return result;
        }

        template <bool B = IsConst, typename std::enable_if<B, int>::type = 0>
        basic_incident_edge_iterator(const basic_incident_edge_iterator<false>& other) noexcept
            : graph_(other.container()),
              vertex_(other.vertex_index()),
              current_(other.neighbor_index()) {}

        value_type operator*() const {
            ensure_dereferenceable();
            return value_type(vertex_iterator_type(graph_, vertex_),
                              vertex_iterator_type(graph_, current_));
        }

        pointer operator->() const {
            cache_ = **this;
            return std::addressof(cache_);
        }

        basic_incident_edge_iterator& operator++() {
            if (graph_ == nullptr || current_ >= graph_->vertices_.size()) {
                throw std::out_of_range("UndirectedGraph::incident_edge_iterator: инкремент недопустимого итератора");
            }
            ++current_;
            seek_forward();
            return *this;
        }

        basic_incident_edge_iterator operator++(int) {
            basic_incident_edge_iterator copy(*this);
            ++(*this);
            return copy;
        }

        basic_incident_edge_iterator& operator--() {
            if (graph_ == nullptr || current_ == 0) {
                throw std::out_of_range("UndirectedGraph::incident_edge_iterator: уменьшение невозможно");
            }
            const size_type count = graph_->vertices_.size();
            if (current_ > count) {
                current_ = count;
            }
            --current_;
            while (graph_->adjacency_[vertex_][current_] == 0) {
                if (current_ == 0) {
                    throw std::out_of_range("UndirectedGraph::incident_edge_iterator: уменьшение невозможно");
                }
                --current_;
            }
            return *this;
        }

        basic_incident_edge_iterator operator--(int) {
            basic_incident_edge_iterator copy(*this);
            --(*this);
            return copy;
        }

        template <bool Other>
        bool operator==(const basic_incident_edge_iterator<Other>& other) const noexcept {
            return graph_ == other.container() && vertex_ == other.vertex_index() &&
                   current_ == other.neighbor_index();
        }

        template <bool Other>
        bool operator!=(const basic_incident_edge_iterator<Other>& other) const noexcept {
            return !(*this == other);
        }

        graph_type* container() const noexcept { return graph_; }
        size_type vertex_index() const noexcept { return vertex_; }
        size_type neighbor_index() const noexcept { return current_; }
        size_type source_index() const noexcept { return vertex_; }
        size_type target_index() const noexcept { return current_; }

    private:
        void ensure_dereferenceable() const {
            if (graph_ == nullptr || vertex_ >= graph_->vertices_.size() ||
                current_ >= graph_->vertices_.size() ||
                graph_->adjacency_[vertex_][current_] == 0) {
                throw std::out_of_range("UndirectedGraph::incident_edge_iterator: разыменование недопустимого итератора");
            }
        }

        void seek_forward() {
            const size_type count = graph_->vertices_.size();
            while (current_ < count && graph_->adjacency_[vertex_][current_] == 0) {
                ++current_;
            }
        }

        graph_type* graph_ = nullptr;
        size_type vertex_ = 0;
        size_type current_ = 0;
        mutable value_type cache_{};
    };

    // ========================================================================
    // Итератор вершин, смежных заданной вершине.
    // Разыменование даёт итератор на смежную вершину.
    // ========================================================================
    template <bool IsConst>
    class basic_adjacent_vertex_iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using vertex_iterator_type = basic_vertex_iterator<IsConst>;
        using value_type = vertex_iterator_type;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = value_type;
        using graph_type = typename std::conditional<IsConst, const UndirectedGraph, UndirectedGraph>::type;

        basic_adjacent_vertex_iterator() noexcept = default;

        basic_adjacent_vertex_iterator(graph_type* graph, size_type vertex)
            : graph_(graph), vertex_(vertex) {
            if (graph_ == nullptr) {
                return;
            }
            if (vertex_ >= graph_->vertices_.size()) {
                throw std::out_of_range("UndirectedGraph::adjacent_vertex_iterator: вершина не существует");
            }
            seek_forward();
        }

        static basic_adjacent_vertex_iterator make_end(graph_type* graph, size_type vertex) noexcept {
            basic_adjacent_vertex_iterator result;
            result.graph_ = graph;
            result.vertex_ = vertex;
            result.current_ = (graph != nullptr) ? graph->vertices_.size() : 0;
            return result;
        }

        template <bool B = IsConst, typename std::enable_if<B, int>::type = 0>
        basic_adjacent_vertex_iterator(const basic_adjacent_vertex_iterator<false>& other) noexcept
            : graph_(other.container()),
              vertex_(other.vertex_index()),
              current_(other.neighbor_index()) {}

        value_type operator*() const {
            ensure_dereferenceable();
            return vertex_iterator_type(graph_, current_);
        }

        pointer operator->() const {
            cache_ = **this;
            return std::addressof(cache_);
        }

        basic_adjacent_vertex_iterator& operator++() {
            if (graph_ == nullptr || current_ >= graph_->vertices_.size()) {
                throw std::out_of_range("UndirectedGraph::adjacent_vertex_iterator: инкремент недопустимого итератора");
            }
            ++current_;
            seek_forward();
            return *this;
        }

        basic_adjacent_vertex_iterator operator++(int) {
            basic_adjacent_vertex_iterator copy(*this);
            ++(*this);
            return copy;
        }

        basic_adjacent_vertex_iterator& operator--() {
            if (graph_ == nullptr || current_ == 0) {
                throw std::out_of_range("UndirectedGraph::adjacent_vertex_iterator: уменьшение невозможно");
            }
            const size_type count = graph_->vertices_.size();
            if (current_ > count) {
                current_ = count;
            }
            --current_;
            while (graph_->adjacency_[vertex_][current_] == 0) {
                if (current_ == 0) {
                    throw std::out_of_range("UndirectedGraph::adjacent_vertex_iterator: уменьшение невозможно");
                }
                --current_;
            }
            return *this;
        }

        basic_adjacent_vertex_iterator operator--(int) {
            basic_adjacent_vertex_iterator copy(*this);
            --(*this);
            return copy;
        }

        template <bool Other>
        bool operator==(const basic_adjacent_vertex_iterator<Other>& other) const noexcept {
            return graph_ == other.container() && vertex_ == other.vertex_index() &&
                   current_ == other.neighbor_index();
        }

        template <bool Other>
        bool operator!=(const basic_adjacent_vertex_iterator<Other>& other) const noexcept {
            return !(*this == other);
        }

        graph_type* container() const noexcept { return graph_; }
        size_type vertex_index() const noexcept { return vertex_; }
        size_type neighbor_index() const noexcept { return current_; }
        size_type index() const noexcept { return current_; }

    private:
        void ensure_dereferenceable() const {
            if (graph_ == nullptr || vertex_ >= graph_->vertices_.size() ||
                current_ >= graph_->vertices_.size() ||
                graph_->adjacency_[vertex_][current_] == 0) {
                throw std::out_of_range("UndirectedGraph::adjacent_vertex_iterator: разыменование недопустимого итератора");
            }
        }

        void seek_forward() {
            const size_type count = graph_->vertices_.size();
            while (current_ < count && graph_->adjacency_[vertex_][current_] == 0) {
                ++current_;
            }
        }

        graph_type* graph_ = nullptr;
        size_type vertex_ = 0;
        size_type current_ = 0;
        mutable value_type cache_{};
    };

    // Публичные псевдонимы типов итераторов.
    using vertex_iterator = basic_vertex_iterator<false>;
    using const_vertex_iterator = basic_vertex_iterator<true>;
    using edge_iterator = basic_edge_iterator<false>;
    using const_edge_iterator = basic_edge_iterator<true>;
    using incident_edge_iterator = basic_incident_edge_iterator<false>;
    using const_incident_edge_iterator = basic_incident_edge_iterator<true>;
    using adjacent_vertex_iterator = basic_adjacent_vertex_iterator<false>;
    using const_adjacent_vertex_iterator = basic_adjacent_vertex_iterator<true>;

    using reverse_vertex_iterator = basic_reverse_iterator<vertex_iterator>;
    using const_reverse_vertex_iterator = basic_reverse_iterator<const_vertex_iterator>;
    using reverse_edge_iterator = basic_reverse_iterator<edge_iterator>;
    using const_reverse_edge_iterator = basic_reverse_iterator<const_edge_iterator>;
    using reverse_incident_edge_iterator = basic_reverse_iterator<incident_edge_iterator>;
    using const_reverse_incident_edge_iterator = basic_reverse_iterator<const_incident_edge_iterator>;
    using reverse_adjacent_vertex_iterator = basic_reverse_iterator<adjacent_vertex_iterator>;
    using const_reverse_adjacent_vertex_iterator = basic_reverse_iterator<const_adjacent_vertex_iterator>;

    // Псевдонимы для значений, которые возвращают итераторы рёбер.
    using edge_type = std::pair<vertex_iterator, vertex_iterator>;
    using const_edge_type = std::pair<const_vertex_iterator, const_vertex_iterator>;

    // ========================================================================
    // Конструкторы, деструктор, присваивание.
    // ========================================================================
    UndirectedGraph() = default;

    UndirectedGraph(const UndirectedGraph& other)
        : vertices_(other.vertices_),
          adjacency_(other.adjacency_),
          edge_count_(other.edge_count_) {}

    UndirectedGraph(UndirectedGraph&& other) noexcept
        : vertices_(std::move(other.vertices_)),
          adjacency_(std::move(other.adjacency_)),
          edge_count_(other.edge_count_) {
        other.clear();
    }

    ~UndirectedGraph() = default;

    UndirectedGraph& operator=(const UndirectedGraph& other) {
        if (this != &other) {
            vertices_ = other.vertices_;
            adjacency_ = other.adjacency_;
            edge_count_ = other.edge_count_;
        }
        return *this;
    }

    UndirectedGraph& operator=(UndirectedGraph&& other) noexcept {
        if (this != &other) {
            vertices_ = std::move(other.vertices_);
            adjacency_ = std::move(other.adjacency_);
            edge_count_ = other.edge_count_;
            other.clear();
        }
        return *this;
    }

    void swap(UndirectedGraph& other) noexcept {
        vertices_.swap(other.vertices_);
        adjacency_.swap(other.adjacency_);
        std::swap(edge_count_, other.edge_count_);
    }

    // ========================================================================
    // Ёмкость и очистка.
    // ========================================================================
    bool empty() const noexcept { return vertices_.empty(); }
    size_type size() const noexcept { return vertices_.size(); }
    size_type vertex_count() const noexcept { return vertices_.size(); }
    size_type edge_count() const noexcept { return edge_count_; }

    void clear() noexcept {
        vertices_.clear();
        adjacency_.clear();
        edge_count_ = 0;
    }

    // ========================================================================
    // Проверка присутствия вершин и рёбер.
    // ========================================================================
    bool contains_vertex(const_reference value) const {
        for (size_type i = 0; i < vertices_.size(); ++i) {
            if (vertices_[i] == value) {
                return true;
            }
        }
        return false;
    }

    bool contains_vertex(const_vertex_iterator position) const noexcept {
        return position.container() == this && position.index() < vertices_.size();
    }

    vertex_iterator find_vertex(const_reference value) {
        for (size_type i = 0; i < vertices_.size(); ++i) {
            if (vertices_[i] == value) {
                return vertex_iterator(this, i);
            }
        }
        return vertex_end();
    }

    const_vertex_iterator find_vertex(const_reference value) const {
        for (size_type i = 0; i < vertices_.size(); ++i) {
            if (vertices_[i] == value) {
                return const_vertex_iterator(this, i);
            }
        }
        return vertex_end();
    }

    bool contains_edge(const_vertex_iterator first, const_vertex_iterator second) const {
        if (first.container() != this || second.container() != this) {
            throw InvalidIteratorException("UndirectedGraph::contains_edge: итератор принадлежит другому графу");
        }
        if (first.index() >= vertices_.size() || second.index() >= vertices_.size()) {
            return false;
        }
        if (first.index() == second.index()) {
            return false;  // петель нет
        }
        const size_type row = std::min(first.index(), second.index());
        const size_type column = std::max(first.index(), second.index());
        return adjacency_[row][column] != 0;
    }

    bool contains_edge(const_edge_iterator position) const noexcept {
        if (position.container() != this || position.position() >= total_positions()) {
            return false;
        }
        const std::pair<size_type, size_type> ends = edge_vertices(position.position());
        return adjacency_[ends.first][ends.second] != 0;
    }

    edge_iterator find_edge(const_vertex_iterator first, const_vertex_iterator second) {
        if (!contains_edge(first, second)) {
            return edge_end();
        }
        const size_type row = std::min(first.index(), second.index());
        const size_type column = std::max(first.index(), second.index());
        return edge_iterator(this, edge_position(row, column));
    }

    const_edge_iterator find_edge(const_vertex_iterator first, const_vertex_iterator second) const {
        if (!contains_edge(first, second)) {
            return edge_end();
        }
        const size_type row = std::min(first.index(), second.index());
        const size_type column = std::max(first.index(), second.index());
        return const_edge_iterator(this, edge_position(row, column));
    }

    // ========================================================================
    // Степени.
    // ========================================================================
    size_type degree(const_vertex_iterator position) const {
        validate_vertex(position);
        size_type result = 0;
        for (size_type i = 0; i < vertices_.size(); ++i) {
            if (adjacency_[position.index()][i] != 0) {
                ++result;
            }
        }
        return result;
    }

    size_type edge_degree(const_edge_iterator position) const {
        validate_edge(position);
        return 2;  // у простого неориентированного графа у каждого ребра два конца
    }

    // ========================================================================
    // Добавление элементов.
    // ========================================================================
    vertex_iterator add_vertex(const_reference value) {
        vertices_.push_back(value);
        const size_type count = vertices_.size();

        adjacency_.push_back(std::vector<unsigned char>(count, 0));
        for (size_type i = 0; i + 1 < count; ++i) {
            adjacency_[i].push_back(0);
        }

        return vertex_iterator(this, count - 1);
    }

    vertex_iterator add_vertex(value_type&& value) {
        vertices_.push_back(std::move(value));
        const size_type count = vertices_.size();

        adjacency_.push_back(std::vector<unsigned char>(count, 0));
        for (size_type i = 0; i + 1 < count; ++i) {
            adjacency_[i].push_back(0);
        }

        return vertex_iterator(this, count - 1);
    }

    edge_iterator add_edge(const_vertex_iterator first, const_vertex_iterator second) {
        validate_vertex(first);
        validate_vertex(second);
        if (first.index() == second.index()) {
            throw LoopNotAllowedException();
        }

        const size_type row = std::min(first.index(), second.index());
        const size_type column = std::max(first.index(), second.index());
        if (adjacency_[row][column] != 0) {
            throw DuplicateEdgeException();
        }

        adjacency_[row][column] = 1;
        adjacency_[column][row] = 1;
        ++edge_count_;
        return edge_iterator(this, edge_position(row, column));
    }

    // ========================================================================
    // Удаление элементов.
    // ========================================================================
    vertex_iterator remove_vertex(const_vertex_iterator position) {
        validate_vertex(position);
        const size_type index = position.index();
        const size_type removed_edges = degree(position);

        vertices_.erase(vertices_.begin() + static_cast<difference_type>(index));
        adjacency_.erase(adjacency_.begin() + static_cast<difference_type>(index));
        for (size_type i = 0; i < adjacency_.size(); ++i) {
            adjacency_[i].erase(adjacency_[i].begin() + static_cast<difference_type>(index));
        }
        edge_count_ -= removed_edges;

        return vertex_iterator(this, std::min(index, vertices_.size()));
    }

    edge_iterator remove_edge(edge_iterator position) {
        validate_edge(position);
        const std::pair<size_type, size_type> ends = edge_vertices(position.position());
        adjacency_[ends.first][ends.second] = 0;
        adjacency_[ends.second][ends.first] = 0;
        --edge_count_;

        // Возвращаем итератор на следующее ребро (или end, если рёбер больше нет).
        return edge_iterator(this, position.position());
    }

    void remove_edge(const_vertex_iterator first, const_vertex_iterator second) {
        edge_iterator position = find_edge(first, second);
        if (position == edge_end()) {
            throw EdgeNotFoundException();
        }
        remove_edge(position);
    }

    // ========================================================================
    // Доступ к элементам.
    // ========================================================================
    reference vertex_value(vertex_iterator position) {
        validate_vertex(position);
        return vertices_[position.index()];
    }

    const_reference vertex_value(const_vertex_iterator position) const {
        validate_vertex(position);
        return vertices_[position.index()];
    }

    void set_vertex_value(vertex_iterator position, const_reference value) {
        vertex_value(position) = value;
    }

    vertex_iterator edge_source(edge_iterator position) {
        validate_edge(position);
        return position.source();
    }

    const_vertex_iterator edge_source(const_edge_iterator position) const {
        validate_edge(position);
        return position.source();
    }

    vertex_iterator edge_target(edge_iterator position) {
        validate_edge(position);
        return position.target();
    }

    const_vertex_iterator edge_target(const_edge_iterator position) const {
        validate_edge(position);
        return position.target();
    }

    // ========================================================================
    // Итераторы вершин.
    // ========================================================================
    vertex_iterator vertex_begin() noexcept { return vertex_iterator(this, 0); }
    vertex_iterator vertex_end() noexcept { return vertex_iterator(this, vertices_.size()); }
    const_vertex_iterator vertex_begin() const noexcept { return const_vertex_iterator(this, 0); }
    const_vertex_iterator vertex_end() const noexcept { return const_vertex_iterator(this, vertices_.size()); }
    const_vertex_iterator vertex_cbegin() const noexcept { return const_vertex_iterator(this, 0); }
    const_vertex_iterator vertex_cend() const noexcept { return const_vertex_iterator(this, vertices_.size()); }

    // Имена begin()/end() позволяют использовать range-based for по вершинам.
    vertex_iterator begin() noexcept { return vertex_begin(); }
    vertex_iterator end() noexcept { return vertex_end(); }
    const_vertex_iterator begin() const noexcept { return vertex_begin(); }
    const_vertex_iterator end() const noexcept { return vertex_end(); }
    const_vertex_iterator cbegin() const noexcept { return vertex_cbegin(); }
    const_vertex_iterator cend() const noexcept { return vertex_cend(); }

    reverse_vertex_iterator vertex_rbegin() noexcept { return reverse_vertex_iterator(vertex_end()); }
    reverse_vertex_iterator vertex_rend() noexcept { return reverse_vertex_iterator(vertex_begin()); }
    const_reverse_vertex_iterator vertex_rbegin() const noexcept { return const_reverse_vertex_iterator(vertex_end()); }
    const_reverse_vertex_iterator vertex_rend() const noexcept { return const_reverse_vertex_iterator(vertex_begin()); }
    const_reverse_vertex_iterator vertex_crbegin() const noexcept { return const_reverse_vertex_iterator(vertex_cend()); }
    const_reverse_vertex_iterator vertex_crend() const noexcept { return const_reverse_vertex_iterator(vertex_cbegin()); }

    reverse_vertex_iterator rbegin() noexcept { return vertex_rbegin(); }
    reverse_vertex_iterator rend() noexcept { return vertex_rend(); }
    const_reverse_vertex_iterator rbegin() const noexcept { return vertex_rbegin(); }
    const_reverse_vertex_iterator rend() const noexcept { return vertex_rend(); }
    const_reverse_vertex_iterator crbegin() const noexcept { return vertex_crbegin(); }
    const_reverse_vertex_iterator crend() const noexcept { return vertex_crend(); }

    // ========================================================================
    // Итераторы рёбер.
    // ========================================================================
    edge_iterator edge_begin() noexcept { return edge_iterator(this, 0); }
    edge_iterator edge_end() noexcept { return edge_iterator(this, total_positions()); }
    const_edge_iterator edge_begin() const noexcept { return const_edge_iterator(this, 0); }
    const_edge_iterator edge_end() const noexcept { return const_edge_iterator(this, total_positions()); }
    const_edge_iterator edge_cbegin() const noexcept { return const_edge_iterator(this, 0); }
    const_edge_iterator edge_cend() const noexcept { return const_edge_iterator(this, total_positions()); }

    reverse_edge_iterator edge_rbegin() noexcept { return reverse_edge_iterator(edge_end()); }
    reverse_edge_iterator edge_rend() noexcept { return reverse_edge_iterator(edge_begin()); }
    const_reverse_edge_iterator edge_rbegin() const noexcept { return const_reverse_edge_iterator(edge_end()); }
    const_reverse_edge_iterator edge_rend() const noexcept { return const_reverse_edge_iterator(edge_begin()); }
    const_reverse_edge_iterator edge_crbegin() const noexcept { return const_reverse_edge_iterator(edge_cend()); }
    const_reverse_edge_iterator edge_crend() const noexcept { return const_reverse_edge_iterator(edge_cbegin()); }

    // ========================================================================
    // Итераторы рёбер, инцидентных вершине.
    // ========================================================================
    incident_edge_iterator incident_begin(const_vertex_iterator vertex) {
        validate_vertex(vertex);
        return incident_edge_iterator(this, vertex.index());
    }

    incident_edge_iterator incident_end(const_vertex_iterator vertex) {
        validate_vertex(vertex);
        return incident_edge_iterator::make_end(this, vertex.index());
    }

    const_incident_edge_iterator incident_begin(const_vertex_iterator vertex) const {
        validate_vertex(vertex);
        return const_incident_edge_iterator(this, vertex.index());
    }

    const_incident_edge_iterator incident_end(const_vertex_iterator vertex) const {
        validate_vertex(vertex);
        return const_incident_edge_iterator::make_end(this, vertex.index());
    }

    const_incident_edge_iterator incident_cbegin(const_vertex_iterator vertex) const {
        return incident_begin(vertex);
    }

    const_incident_edge_iterator incident_cend(const_vertex_iterator vertex) const {
        return incident_end(vertex);
    }

    reverse_incident_edge_iterator incident_rbegin(const_vertex_iterator vertex) {
        return reverse_incident_edge_iterator(incident_end(vertex));
    }

    reverse_incident_edge_iterator incident_rend(const_vertex_iterator vertex) {
        return reverse_incident_edge_iterator(incident_begin(vertex));
    }

    const_reverse_incident_edge_iterator incident_rbegin(const_vertex_iterator vertex) const {
        return const_reverse_incident_edge_iterator(incident_end(vertex));
    }

    const_reverse_incident_edge_iterator incident_rend(const_vertex_iterator vertex) const {
        return const_reverse_incident_edge_iterator(incident_begin(vertex));
    }

    const_reverse_incident_edge_iterator incident_crbegin(const_vertex_iterator vertex) const {
        return const_reverse_incident_edge_iterator(incident_cend(vertex));
    }

    const_reverse_incident_edge_iterator incident_crend(const_vertex_iterator vertex) const {
        return const_reverse_incident_edge_iterator(incident_cbegin(vertex));
    }

    // ========================================================================
    // Итераторы вершин, смежных вершине.
    // ========================================================================
    adjacent_vertex_iterator adjacent_begin(const_vertex_iterator vertex) {
        validate_vertex(vertex);
        return adjacent_vertex_iterator(this, vertex.index());
    }

    adjacent_vertex_iterator adjacent_end(const_vertex_iterator vertex) {
        validate_vertex(vertex);
        return adjacent_vertex_iterator::make_end(this, vertex.index());
    }

    const_adjacent_vertex_iterator adjacent_begin(const_vertex_iterator vertex) const {
        validate_vertex(vertex);
        return const_adjacent_vertex_iterator(this, vertex.index());
    }

    const_adjacent_vertex_iterator adjacent_end(const_vertex_iterator vertex) const {
        validate_vertex(vertex);
        return const_adjacent_vertex_iterator::make_end(this, vertex.index());
    }

    const_adjacent_vertex_iterator adjacent_cbegin(const_vertex_iterator vertex) const {
        return adjacent_begin(vertex);
    }

    const_adjacent_vertex_iterator adjacent_cend(const_vertex_iterator vertex) const {
        return adjacent_end(vertex);
    }

    reverse_adjacent_vertex_iterator adjacent_rbegin(const_vertex_iterator vertex) {
        return reverse_adjacent_vertex_iterator(adjacent_end(vertex));
    }

    reverse_adjacent_vertex_iterator adjacent_rend(const_vertex_iterator vertex) {
        return reverse_adjacent_vertex_iterator(adjacent_begin(vertex));
    }

    const_reverse_adjacent_vertex_iterator adjacent_rbegin(const_vertex_iterator vertex) const {
        return const_reverse_adjacent_vertex_iterator(adjacent_end(vertex));
    }

    const_reverse_adjacent_vertex_iterator adjacent_rend(const_vertex_iterator vertex) const {
        return const_reverse_adjacent_vertex_iterator(adjacent_begin(vertex));
    }

    const_reverse_adjacent_vertex_iterator adjacent_crbegin(const_vertex_iterator vertex) const {
        return const_reverse_adjacent_vertex_iterator(adjacent_cend(vertex));
    }

    const_reverse_adjacent_vertex_iterator adjacent_crend(const_vertex_iterator vertex) const {
        return const_reverse_adjacent_vertex_iterator(adjacent_cbegin(vertex));
    }

    // ========================================================================
    // Сравнение графов.
    // Порядок: сначала лексикографически сравниваются значения вершин,
    // затем — последовательности рёбер (по индексам концов).
    // ========================================================================
    int compare(const UndirectedGraph& other) const {
        const size_type common = std::min(vertices_.size(), other.vertices_.size());
        for (size_type i = 0; i < common; ++i) {
            if (vertices_[i] < other.vertices_[i]) {
                return -1;
            }
            if (other.vertices_[i] < vertices_[i]) {
                return 1;
            }
        }
        if (vertices_.size() != other.vertices_.size()) {
            return vertices_.size() < other.vertices_.size() ? -1 : 1;
        }

        const_edge_iterator left = edge_cbegin();
        const_edge_iterator left_end = edge_cend();
        const_edge_iterator right = other.edge_cbegin();
        const_edge_iterator right_end = other.edge_cend();

        while (left != left_end && right != right_end) {
            const std::pair<size_type, size_type> a = edge_vertices(left.position());
            const std::pair<size_type, size_type> b = other.edge_vertices(right.position());
            if (a.first != b.first) {
                return a.first < b.first ? -1 : 1;
            }
            if (a.second != b.second) {
                return a.second < b.second ? -1 : 1;
            }
            ++left;
            ++right;
        }

        if (left != left_end) {
            return 1;
        }
        if (right != right_end) {
            return -1;
        }
        return 0;
    }

    bool operator==(const UndirectedGraph& other) const { return compare(other) == 0; }
    bool operator!=(const UndirectedGraph& other) const { return compare(other) != 0; }
    bool operator<(const UndirectedGraph& other) const { return compare(other) < 0; }
    bool operator>(const UndirectedGraph& other) const { return compare(other) > 0; }
    bool operator<=(const UndirectedGraph& other) const { return compare(other) <= 0; }
    bool operator>=(const UndirectedGraph& other) const { return compare(other) >= 0; }

private:
    // Количество всех возможных пар вершин (i < j) — длина обхода рёбер.
    size_type total_positions() const noexcept {
        const size_type count = vertices_.size();
        return count < 2 ? 0 : count * (count - 1) / 2;
    }

    // Позиция пары (row, column) в обходе верхнего треугольника матрицы.
    size_type edge_position(size_type row, size_type column) const noexcept {
        const size_type count = vertices_.size();
        const size_type row_start = row * (2 * count - row - 1) / 2;
        return row_start + (column - row - 1);
    }

    // Восстановление пары вершин по позиции в обходе рёбер.
    std::pair<size_type, size_type> edge_vertices(size_type position) const noexcept {
        size_type row = 0;
        size_type row_size = vertices_.size() - 1;
        while (position >= row_size) {
            position -= row_size;
            ++row;
            --row_size;
        }
        return std::make_pair(row, row + 1 + position);
    }

    void validate_vertex(const_vertex_iterator position) const {
        if (position.container() != this) {
            throw InvalidIteratorException("UndirectedGraph: итератор вершины принадлежит другому графу");
        }
        if (position.index() >= vertices_.size()) {
            throw VertexNotFoundException();
        }
    }

    void validate_edge(const_edge_iterator position) const {
        if (position.container() != this) {
            throw InvalidIteratorException("UndirectedGraph: итератор ребра принадлежит другому графу");
        }
        if (position.position() >= total_positions()) {
            throw EdgeNotFoundException();
        }
        const std::pair<size_type, size_type> ends = edge_vertices(position.position());
        if (adjacency_[ends.first][ends.second] == 0) {
            throw EdgeNotFoundException();
        }
    }

    std::vector<value_type> vertices_;
    std::vector<std::vector<unsigned char>> adjacency_;
    size_type edge_count_ = 0;
};

// ----------------------------------------------------------------------------
// Текстовое представление. Построено итераторами контейнера и обобщённым
// алгоритмом std::for_each, как требуется в задании.
// ----------------------------------------------------------------------------
template <typename CharT, typename Traits, typename T>
std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& os,
                                              const UndirectedGraph<T>& graph) {
    os << "UndirectedGraph{вершины: [";
    bool first = true;
    std::for_each(graph.cbegin(), graph.cend(), [&os, &first](const T& value) {
        if (!first) {
            os << ", ";
        }
        first = false;
        os << value;
    });

    os << "], рёбра: [";
    first = true;
    std::for_each(graph.edge_cbegin(), graph.edge_cend(), [&os, &first](const auto& edge) {
        if (!first) {
            os << ", ";
        }
        first = false;
        os << '(' << *edge.first << ", " << *edge.second << ')';
    });
    os << "]}";
    return os;
}

}  // namespace lab4
