#include "lab4/demo_types.hpp"
#include "lab4/graph.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

using StringGraph = lab4::UndirectedGraph<std::string>;

// Демонстрационный граф:
//   A --- B
//    \   /
//      C --- D
StringGraph make_graph() {
    StringGraph graph;
    const auto a = graph.add_vertex("A");
    const auto b = graph.add_vertex("B");
    const auto c = graph.add_vertex("C");
    const auto d = graph.add_vertex("D");
    graph.add_edge(a, b);
    graph.add_edge(b, c);
    graph.add_edge(a, c);
    graph.add_edge(c, d);
    return graph;
}

std::vector<std::string> collect_vertices(const StringGraph& graph) {
    std::vector<std::string> result;
    for (auto it = graph.begin(); it != graph.end(); ++it) {
        result.push_back(*it);
    }
    return result;
}

std::vector<std::pair<std::string, std::string>> collect_edges(const StringGraph& graph) {
    std::vector<std::pair<std::string, std::string>> result;
    for (auto it = graph.edge_begin(); it != graph.edge_end(); ++it) {
        result.emplace_back(*it->first, *it->second);
    }
    return result;
}

}  // namespace

// ============================================================================
// Конструкторы, ёмкость, очистка.
// ============================================================================
TEST_CASE(Graph, DefaultConstructorCreatesEmptyGraph) {
    const lab4::UndirectedGraph<int> graph;

    CHECK(graph.empty());
    CHECK_EQ(graph.size(), std::size_t{0});
    CHECK_EQ(graph.vertex_count(), std::size_t{0});
    CHECK_EQ(graph.edge_count(), std::size_t{0});
    CHECK(graph.begin() == graph.end());
    CHECK(graph.cbegin() == graph.cend());
    CHECK(graph.vertex_begin() == graph.vertex_end());
    CHECK(graph.vertex_cbegin() == graph.vertex_cend());
    CHECK(graph.rbegin() == graph.rend());
    CHECK(graph.crbegin() == graph.crend());
    CHECK(graph.vertex_rbegin() == graph.vertex_rend());
    CHECK(graph.vertex_crbegin() == graph.vertex_crend());
    CHECK(graph.edge_begin() == graph.edge_end());
    CHECK(graph.edge_cbegin() == graph.edge_cend());
    CHECK(graph.edge_rbegin() == graph.edge_rend());
    CHECK(graph.edge_crbegin() == graph.edge_crend());
}

TEST_CASE(Graph, AddVerticesAndLookup) {
    StringGraph graph;

    const auto a = graph.add_vertex("A");
    const auto b = graph.add_vertex(std::string("B"));
    const auto c = graph.add_vertex("C");

    CHECK_FALSE(graph.empty());
    CHECK_EQ(graph.size(), std::size_t{3});
    CHECK_EQ(graph.vertex_count(), std::size_t{3});
    CHECK_EQ(a.index(), std::size_t{0});
    CHECK_EQ(b.index(), std::size_t{1});
    CHECK_EQ(c.index(), std::size_t{2});
    CHECK_EQ(*a, std::string("A"));
    CHECK_EQ(*b, std::string("B"));
    CHECK_EQ(a->size(), std::size_t{1});

    CHECK(graph.contains_vertex("A"));
    CHECK(graph.contains_vertex("B"));
    CHECK(graph.contains_vertex("C"));
    CHECK_FALSE(graph.contains_vertex("Z"));
    CHECK(graph.contains_vertex(a));
    CHECK_FALSE(graph.contains_vertex(graph.end()));

    const auto found = graph.find_vertex("B");
    CHECK(found != graph.end());
    CHECK_EQ(*found, std::string("B"));
    CHECK(graph.find_vertex("Z") == graph.end());

    const StringGraph& constant_graph = graph;
    const auto constant_found = constant_graph.find_vertex("C");
    CHECK(constant_found != constant_graph.end());
    CHECK_EQ(*constant_found, std::string("C"));
    CHECK(constant_graph.find_vertex("Z") == constant_graph.end());

    CHECK_EQ(graph.vertex_value(a), std::string("A"));
    graph.set_vertex_value(a, "AA");
    CHECK_EQ(graph.vertex_value(a), std::string("AA"));
    CHECK_EQ(constant_graph.vertex_value(constant_graph.begin()), std::string("AA"));
}

TEST_CASE(Graph, DuplicateVertexValuesAreAllowed) {
    StringGraph graph;
    const auto first = graph.add_vertex("X");
    const auto second = graph.add_vertex("X");

    CHECK_EQ(graph.vertex_count(), std::size_t{2});
    CHECK(graph.contains_vertex("X"));
    CHECK_EQ(graph.find_vertex("X").index(), first.index());
    CHECK_NE(first.index(), second.index());
}

TEST_CASE(Graph, ClearMakesGraphEmptyAndReusable) {
    StringGraph graph = make_graph();
    CHECK_EQ(graph.vertex_count(), std::size_t{4});
    CHECK_EQ(graph.edge_count(), std::size_t{4});

    graph.clear();

    CHECK(graph.empty());
    CHECK_EQ(graph.vertex_count(), std::size_t{0});
    CHECK_EQ(graph.edge_count(), std::size_t{0});
    CHECK(graph.begin() == graph.end());
    CHECK(graph.edge_begin() == graph.edge_end());

    const auto a = graph.add_vertex("A");
    const auto b = graph.add_vertex("B");
    graph.add_edge(a, b);
    CHECK_EQ(graph.vertex_count(), std::size_t{2});
    CHECK_EQ(graph.edge_count(), std::size_t{1});
    CHECK(graph.contains_edge(a, b));
}

TEST_CASE(Graph, SwapExchangesContents) {
    StringGraph first = make_graph();

    StringGraph second;
    const auto x = second.add_vertex("X");
    const auto y = second.add_vertex("Y");
    second.add_edge(x, y);

    first.swap(second);

    CHECK_EQ(first.vertex_count(), std::size_t{2});
    CHECK_EQ(first.edge_count(), std::size_t{1});
    CHECK(first.contains_vertex("X"));
    CHECK_EQ(second.vertex_count(), std::size_t{4});
    CHECK_EQ(second.edge_count(), std::size_t{4});
    CHECK(second.contains_vertex("A"));
}

// ============================================================================
// Рёбра, степени, проверки.
// ============================================================================
TEST_CASE(Graph, AddEdgesAndQueryDegrees) {
    StringGraph graph = make_graph();

    CHECK_EQ(graph.edge_count(), std::size_t{4});
    CHECK_EQ(graph.degree(graph.find_vertex("A")), std::size_t{2});
    CHECK_EQ(graph.degree(graph.find_vertex("B")), std::size_t{2});
    CHECK_EQ(graph.degree(graph.find_vertex("C")), std::size_t{3});
    CHECK_EQ(graph.degree(graph.find_vertex("D")), std::size_t{1});

    const auto a = graph.find_vertex("A");
    const auto b = graph.find_vertex("B");
    const auto c = graph.find_vertex("C");

    CHECK(graph.contains_edge(a, b));
    CHECK(graph.contains_edge(b, a));
    CHECK(graph.contains_edge(a, c));

    const auto edge_ab = graph.find_edge(a, b);
    CHECK(edge_ab != graph.edge_end());
    CHECK(graph.contains_edge(edge_ab));
    CHECK_EQ(graph.edge_degree(edge_ab), std::size_t{2});
    CHECK_EQ(*graph.edge_source(edge_ab), std::string("A"));
    CHECK_EQ(*graph.edge_target(edge_ab), std::string("B"));
    CHECK_EQ(*edge_ab.source(), std::string("A"));
    CHECK_EQ(*edge_ab.target(), std::string("B"));
    CHECK_EQ(edge_ab.source_index(), std::size_t{0});
    CHECK_EQ(edge_ab.target_index(), std::size_t{1});

    CHECK(graph.find_edge(c, c) == graph.edge_end());
    CHECK(graph.find_edge(a, graph.find_vertex("D")) == graph.edge_end());
    CHECK_FALSE(graph.contains_edge(a, graph.find_vertex("D")));
    CHECK_FALSE(graph.contains_edge(a, a));

    const StringGraph& constant_graph = graph;
    const auto const_edge = constant_graph.find_edge(constant_graph.find_vertex("A"),
                                                     constant_graph.find_vertex("C"));
    CHECK(const_edge != constant_graph.edge_end());
    CHECK(constant_graph.contains_edge(const_edge));
    CHECK_EQ(constant_graph.edge_degree(const_edge), std::size_t{2});
    CHECK_EQ(*constant_graph.edge_source(const_edge), std::string("A"));
    CHECK_EQ(*constant_graph.edge_target(const_edge), std::string("C"));
}

TEST_CASE(Graph, AddEdgeRejectsLoopDuplicateAndInvalidIterators) {
    StringGraph graph = make_graph();
    const auto a = graph.find_vertex("A");
    const auto b = graph.find_vertex("B");

    CHECK_THROW(graph.add_edge(a, a), lab4::LoopNotAllowedException);
    CHECK_THROW(graph.add_edge(a, b), lab4::DuplicateEdgeException);
    CHECK_THROW(graph.add_edge(a, graph.end()), lab4::VertexNotFoundException);

    StringGraph other;
    other.add_vertex("A");
    CHECK_THROW(graph.add_edge(a, other.begin()), lab4::InvalidIteratorException);
    CHECK_THROW(graph.contains_edge(a, other.begin()), lab4::InvalidIteratorException);
}

// ============================================================================
// Удаление рёбер.
// ============================================================================
TEST_CASE(Graph, RemoveEdgeByIterator) {
    StringGraph graph = make_graph();
    const auto a = graph.find_vertex("A");
    const auto b = graph.find_vertex("B");

    auto position = graph.find_edge(a, b);
    const auto after = graph.remove_edge(position);

    CHECK_EQ(graph.edge_count(), std::size_t{3});
    CHECK_FALSE(graph.contains_edge(a, b));
    CHECK(graph.contains_edge(b, a) == false);
    CHECK_FALSE(graph.contains_edge(position));
    CHECK(after == graph.edge_begin());  // следующее ребро сдвинулось на позицию удалённого
    CHECK_THROW(*position, std::out_of_range);
    CHECK_THROW(graph.edge_degree(position), lab4::EdgeNotFoundException);

    graph.remove_edge(a, graph.find_vertex("C"));
    CHECK_EQ(graph.edge_count(), std::size_t{2});

    CHECK_THROW(graph.remove_edge(a, graph.find_vertex("D")), lab4::EdgeNotFoundException);
}

TEST_CASE(Graph, RemoveAllEdgesByIterator) {
    StringGraph graph = make_graph();

    std::size_t removed = 0;
    auto it = graph.edge_begin();
    while (it != graph.edge_end()) {
        it = graph.remove_edge(it);
        ++removed;
    }

    CHECK_EQ(removed, std::size_t{4});
    CHECK_EQ(graph.edge_count(), std::size_t{0});
    CHECK(graph.edge_begin() == graph.edge_end());
}

// ============================================================================
// Удаление вершин.
// ============================================================================
TEST_CASE(Graph, RemoveVertexByIterator) {
    StringGraph graph = make_graph();
    const auto c = graph.find_vertex("C");

    const auto next = graph.remove_vertex(c);

    CHECK_EQ(graph.vertex_count(), std::size_t{3});
    CHECK_EQ(graph.edge_count(), std::size_t{1});  // осталось только A-B
    CHECK_EQ(*next, std::string("D"));
    CHECK_FALSE(graph.contains_vertex("C"));
    CHECK(graph.contains_vertex("D"));
    CHECK(graph.contains_edge(graph.find_vertex("A"), graph.find_vertex("B")));
    CHECK_FALSE(graph.contains_edge(graph.find_vertex("A"), graph.find_vertex("D")));
}

TEST_CASE(Graph, RemoveLastAndIsolatedVertex) {
    StringGraph graph;
    const auto a = graph.add_vertex("A");
    const auto b = graph.add_vertex("B");
    graph.add_edge(a, b);

    const auto after_b = graph.remove_vertex(b);
    CHECK(after_b == graph.end());
    CHECK_EQ(graph.edge_count(), std::size_t{0});

    const auto after_a = graph.remove_vertex(a);
    CHECK(after_a == graph.end());
    CHECK(graph.empty());
}

TEST_CASE(Graph, RemoveVertexRejectsInvalidIterator) {
    StringGraph graph = make_graph();

    CHECK_THROW(graph.remove_vertex(graph.end()), lab4::VertexNotFoundException);

    StringGraph other;
    other.add_vertex("X");
    CHECK_THROW(graph.remove_vertex(other.begin()), lab4::InvalidIteratorException);
}

// ============================================================================
// Копирование, присваивание, перемещение.
// ============================================================================
TEST_CASE(Graph, CopyConstructorCreatesDeepCopy) {
    StringGraph original = make_graph();
    StringGraph copy(original);

    CHECK(copy == original);
    CHECK_EQ(copy.vertex_count(), original.vertex_count());
    CHECK_EQ(copy.edge_count(), original.edge_count());

    original.add_vertex("E");
    CHECK_EQ(copy.vertex_count(), std::size_t{4});
    CHECK_NE(copy, original);

    const auto x = copy.add_vertex("X");
    const auto y = copy.find_vertex("A");
    copy.remove_edge(y, copy.find_vertex("B"));
    copy.add_edge(x, y);
    CHECK_EQ(original.edge_count(), std::size_t{4});
}

TEST_CASE(Graph, CopyAssignmentAndSelfAssignment) {
    StringGraph source = make_graph();
    StringGraph target;
    target.add_vertex("Z");

    target = source;
    CHECK(target == source);

    StringGraph& self = target;
    target = self;
    CHECK(target == source);

    target.clear();
    CHECK(target.empty());
    target = source;
    CHECK(target == source);
}

TEST_CASE(Graph, MoveConstructorAndMoveAssignment) {
    StringGraph source = make_graph();

    StringGraph moved(std::move(source));
    CHECK_EQ(moved.vertex_count(), std::size_t{4});
    CHECK_EQ(moved.edge_count(), std::size_t{4});
    CHECK(source.empty());
    CHECK_EQ(source.edge_count(), std::size_t{0});
    source.add_vertex("Z");
    CHECK_EQ(source.vertex_count(), std::size_t{1});
    source.clear();

    StringGraph target;
    target.add_vertex("Z");
    target = std::move(moved);
    CHECK_EQ(target.vertex_count(), std::size_t{4});
    CHECK_EQ(target.edge_count(), std::size_t{4});
    CHECK(moved.empty());
    CHECK_EQ(moved.edge_count(), std::size_t{0});

    StringGraph& self = target;
    target = std::move(self);
    CHECK_EQ(target.vertex_count(), std::size_t{4});
}

// ============================================================================
// Сравнение.
// ============================================================================
TEST_CASE(Graph, EqualityAndOrdering) {
    StringGraph first;
    const auto a1 = first.add_vertex("A");
    const auto b1 = first.add_vertex("B");
    first.add_vertex("C");
    first.add_edge(a1, b1);

    StringGraph same;
    const auto a2 = same.add_vertex("A");
    const auto b2 = same.add_vertex("B");
    same.add_vertex("C");
    same.add_edge(a2, b2);

    CHECK(first == same);
    CHECK_FALSE(first != same);
    CHECK(first <= same);
    CHECK(first >= same);
    CHECK_FALSE(first < same);
    CHECK_FALSE(first > same);

    StringGraph more_edges = same;
    more_edges.add_edge(more_edges.find_vertex("B"), more_edges.find_vertex("C"));
    CHECK(first != more_edges);
    CHECK(first < more_edges);
    CHECK(more_edges > first);
    CHECK(first <= more_edges);
    CHECK(more_edges >= first);

    StringGraph fewer_vertices;
    fewer_vertices.add_vertex("A");
    fewer_vertices.add_vertex("B");
    CHECK(fewer_vertices < first);
    CHECK(first > fewer_vertices);

    StringGraph other_values;
    other_values.add_vertex("A");
    other_values.add_vertex("C");
    other_values.add_vertex("D");
    CHECK(first < other_values);
    CHECK(other_values > first);

    StringGraph other_edge;
    other_edge.add_vertex("A");
    other_edge.add_vertex("B");
    other_edge.add_vertex("C");
    other_edge.add_edge(other_edge.find_vertex("A"), other_edge.find_vertex("C"));
    CHECK(first < other_edge);  // (A,B) < (A,C) по индексам концов
    CHECK(other_edge > first);

    const lab4::UndirectedGraph<int> empty_left;
    const lab4::UndirectedGraph<int> empty_right;
    CHECK(empty_left == empty_right);
    CHECK(empty_left <= empty_right);
    CHECK(empty_left >= empty_right);
}

// ============================================================================
// Текстовое представление.
// ============================================================================
TEST_CASE(Graph, StreamOutput) {
    const StringGraph graph = make_graph();

    std::ostringstream stream;
    stream << graph;

    CHECK_EQ(stream.str(),
             std::string("UndirectedGraph{вершины: [A, B, C, D], рёбра: [(A, B), (A, C), (B, C), (C, D)]}"));
}

TEST_CASE(Graph, StreamOutputOfEmptyGraph) {
    const StringGraph graph;
    std::ostringstream stream;
    stream << graph;
    CHECK_EQ(stream.str(), std::string("UndirectedGraph{вершины: [], рёбра: []}"));
}

TEST_CASE(Graph, StreamOutputOfStudentGraph) {
    lab4::UndirectedGraph<lab4::Student> graph;
    const auto anna = graph.add_vertex(lab4::Student("Анна", 1, 4.5));
    const auto boris = graph.add_vertex(lab4::Student("Борис", 2, 4.0));
    graph.add_edge(anna, boris);

    std::ostringstream stream;
    stream << graph;

    CHECK(stream.str().find("Анна") != std::string::npos);
    CHECK(stream.str().find("Борис") != std::string::npos);
}

// ============================================================================
// Итераторы вершин.
// ============================================================================
TEST_CASE(Graph, VertexIteratorForwardBackwardAndReverse) {
    StringGraph graph = make_graph();

    CHECK_EQ(std::distance(graph.begin(), graph.end()), std::ptrdiff_t{4});

    const std::vector<std::string> expected{"A", "B", "C", "D"};
    CHECK_EQ(collect_vertices(graph), expected);

    std::vector<std::string> backward;
    auto it = graph.end();
    while (it != graph.begin()) {
        --it;
        backward.push_back(*it);
    }
    const std::vector<std::string> expected_backward{"D", "C", "B", "A"};
    CHECK_EQ(backward, expected_backward);

    std::vector<std::string> reversed;
    for (auto reverse_it = graph.rbegin(); reverse_it != graph.rend(); ++reverse_it) {
        reversed.push_back(*reverse_it);
    }
    CHECK_EQ(reversed, expected_backward);

    std::vector<std::string> constant_forward;
    for (auto constant_it = graph.cbegin(); constant_it != graph.cend(); ++constant_it) {
        constant_forward.push_back(*constant_it);
    }
    CHECK_EQ(constant_forward, expected);

    std::vector<std::string> constant_reverse;
    for (auto constant_it = graph.crbegin(); constant_it != graph.crend(); ++constant_it) {
        constant_reverse.push_back(*constant_it);
    }
    CHECK_EQ(constant_reverse, expected_backward);

    StringGraph::const_vertex_iterator converted = graph.begin();
    CHECK(converted == graph.begin());
    CHECK(graph.begin() == converted);
    CHECK_EQ(*converted, std::string("A"));
    CHECK_EQ(converted.index(), std::size_t{0});
    CHECK_EQ(converted->size(), std::size_t{1});

    StringGraph::const_reverse_vertex_iterator converted_reverse = graph.rbegin();
    CHECK(converted_reverse == graph.rbegin());
    CHECK(graph.rbegin() == converted_reverse);
    CHECK_EQ(*converted_reverse, std::string("D"));

    auto post = graph.begin();
    const auto previous = post++;
    CHECK_EQ(*previous, std::string("A"));
    CHECK_EQ(*post, std::string("B"));
    const auto next = post--;
    CHECK_EQ(*next, std::string("B"));
    CHECK_EQ(*post, std::string("A"));
}

TEST_CASE(Graph, EmptyVertexIteratorOperationsThrow) {
    StringGraph graph;

    CHECK_THROW(*graph.begin(), std::out_of_range);
    CHECK_THROW(++graph.begin(), std::out_of_range);
    CHECK_THROW(--graph.begin(), std::out_of_range);

    StringGraph::vertex_iterator empty;
    CHECK_THROW(*empty, std::out_of_range);
    CHECK_THROW(++empty, std::out_of_range);
    CHECK_THROW(--empty, std::out_of_range);
}

// ============================================================================
// Итераторы рёбер.
// ============================================================================
TEST_CASE(Graph, EdgeIteratorForwardBackwardAndReverse) {
    StringGraph graph = make_graph();

    const std::vector<std::pair<std::string, std::string>> expected{
        {"A", "B"}, {"A", "C"}, {"B", "C"}, {"C", "D"},
    };
    CHECK_EQ(collect_edges(graph), expected);

    std::vector<std::pair<std::string, std::string>> backward;
    auto it = graph.edge_end();
    while (it != graph.edge_begin()) {
        --it;
        backward.emplace_back(*it->first, *it->second);
    }
    const std::vector<std::pair<std::string, std::string>> expected_backward{
        {"C", "D"}, {"B", "C"}, {"A", "C"}, {"A", "B"},
    };
    CHECK_EQ(backward, expected_backward);

    std::vector<std::pair<std::string, std::string>> reversed;
    for (auto reverse_it = graph.edge_rbegin(); reverse_it != graph.edge_rend(); ++reverse_it) {
        reversed.emplace_back(*reverse_it->first, *reverse_it->second);
    }
    CHECK_EQ(reversed, expected_backward);

    std::vector<std::pair<std::string, std::string>> constant_forward;
    for (auto constant_it = graph.edge_cbegin(); constant_it != graph.edge_cend(); ++constant_it) {
        constant_forward.emplace_back(*constant_it->first, *constant_it->second);
    }
    CHECK_EQ(constant_forward, expected);

    std::vector<std::pair<std::string, std::string>> constant_reverse;
    for (auto constant_it = graph.edge_crbegin(); constant_it != graph.edge_crend(); ++constant_it) {
        constant_reverse.emplace_back(*constant_it->first, *constant_it->second);
    }
    CHECK_EQ(constant_reverse, expected_backward);

    auto first = graph.edge_begin();
    CHECK_EQ(first.position(), std::size_t{0});
    CHECK_EQ(first.source_index(), std::size_t{0});
    CHECK_EQ(first.target_index(), std::size_t{1});
    CHECK_EQ(*first.source(), std::string("A"));
    CHECK_EQ(*first.target(), std::string("B"));

    auto post = graph.edge_begin();
    const auto previous = post++;
    CHECK_EQ(previous.position(), std::size_t{0});
    CHECK_EQ(post.position(), std::size_t{1});
    const auto next = post--;
    CHECK_EQ(next.position(), std::size_t{1});
    CHECK_EQ(post.position(), std::size_t{0});

    StringGraph::const_edge_iterator converted = graph.edge_begin();
    CHECK(converted == graph.edge_begin());
    CHECK(graph.edge_begin() == converted);

    StringGraph::const_reverse_edge_iterator converted_reverse = graph.edge_rbegin();
    CHECK(converted_reverse == graph.edge_rbegin());
    CHECK(graph.edge_rbegin() == converted_reverse);
    CHECK_EQ(*converted_reverse->first, std::string("C"));
    CHECK_EQ(*converted_reverse->second, std::string("D"));
}

TEST_CASE(Graph, EdgeIteratorInvalidOperationsThrow) {
    StringGraph empty;
    CHECK_THROW(*empty.edge_begin(), std::out_of_range);
    CHECK_THROW(++empty.edge_begin(), std::out_of_range);
    CHECK_THROW(--empty.edge_begin(), std::out_of_range);

    StringGraph single;
    single.add_vertex("A");
    CHECK(single.edge_begin() == single.edge_end());
    CHECK_THROW(--single.edge_end(), std::out_of_range);

    StringGraph graph = make_graph();
    CHECK_THROW(*graph.edge_end(), std::out_of_range);
    CHECK_THROW(++graph.edge_end(), std::out_of_range);
    CHECK_THROW(--graph.edge_begin(), std::out_of_range);

    StringGraph::edge_iterator empty_iterator;
    CHECK_THROW(*empty_iterator, std::out_of_range);
    CHECK_THROW(++empty_iterator, std::out_of_range);
    CHECK_THROW(--empty_iterator, std::out_of_range);
}

TEST_CASE(Graph, EdgeIteratorAfterRemoval) {
    StringGraph graph = make_graph();
    auto removed = graph.find_edge(graph.find_vertex("A"), graph.find_vertex("C"));
    CHECK_EQ(removed.position(), std::size_t{1});

    graph.remove_edge(removed);

    CHECK_FALSE(graph.contains_edge(removed));
    CHECK_THROW(*removed, std::out_of_range);

    auto cursor = removed;
    ++cursor;  // (A,C) удалено, (A,D) отсутствует, следующее — (B,C) на позиции 3
    CHECK_EQ(cursor.position(), std::size_t{3});
    CHECK_EQ(*cursor->first, std::string("B"));
    CHECK_EQ(*cursor->second, std::string("C"));

    auto after = graph.edge_begin();
    CHECK_EQ(after.position(), std::size_t{0});
    ++after;
    CHECK_EQ(after.position(), std::size_t{3});
}

TEST_CASE(Graph, EdgeIteratorOnTwoVertexGraph) {
    StringGraph graph;
    const auto a = graph.add_vertex("A");
    const auto b = graph.add_vertex("B");
    graph.add_edge(a, b);

    auto it = graph.edge_begin();
    CHECK(it != graph.edge_end());
    CHECK_EQ(it.source_index(), std::size_t{0});
    CHECK_EQ(it.target_index(), std::size_t{1});
    ++it;
    CHECK(it == graph.edge_end());

    auto reverse_it = graph.edge_rbegin();
    CHECK(reverse_it != graph.edge_rend());
    CHECK_EQ(*reverse_it->first, std::string("A"));
    CHECK_EQ(*reverse_it->second, std::string("B"));
    ++reverse_it;
    CHECK(reverse_it == graph.edge_rend());
}

// ============================================================================
// Итераторы инцидентных рёбер.
// ============================================================================
TEST_CASE(Graph, IncidentEdgeIterator) {
    StringGraph graph = make_graph();
    const auto c = graph.find_vertex("C");

    std::vector<std::pair<std::string, std::string>> edges;
    for (auto it = graph.incident_begin(c); it != graph.incident_end(c); ++it) {
        edges.emplace_back(*it->first, *it->second);
    }
    const std::vector<std::pair<std::string, std::string>> expected{
        {"C", "A"}, {"C", "B"}, {"C", "D"},
    };
    CHECK_EQ(edges, expected);

    std::vector<std::pair<std::string, std::string>> backward;
    auto it = graph.incident_end(c);
    while (it != graph.incident_begin(c)) {
        --it;
        backward.emplace_back(*it->first, *it->second);
    }
    const std::vector<std::pair<std::string, std::string>> expected_backward{
        {"C", "D"}, {"C", "B"}, {"C", "A"},
    };
    CHECK_EQ(backward, expected_backward);

    std::vector<std::pair<std::string, std::string>> reversed;
    for (auto reverse_it = graph.incident_rbegin(c); reverse_it != graph.incident_rend(c); ++reverse_it) {
        reversed.emplace_back(*reverse_it->first, *reverse_it->second);
    }
    CHECK_EQ(reversed, expected_backward);

    std::vector<std::pair<std::string, std::string>> constant_edges;
    for (auto constant_it = graph.incident_cbegin(c); constant_it != graph.incident_cend(c); ++constant_it) {
        constant_edges.emplace_back(*constant_it->first, *constant_it->second);
    }
    CHECK_EQ(constant_edges, expected);

    std::vector<std::pair<std::string, std::string>> constant_reversed;
    for (auto constant_it = graph.incident_crbegin(c); constant_it != graph.incident_crend(c); ++constant_it) {
        constant_reversed.emplace_back(*constant_it->first, *constant_it->second);
    }
    CHECK_EQ(constant_reversed, expected_backward);

    auto first = graph.incident_begin(c);
    CHECK_EQ(first.vertex_index(), std::size_t{2});
    CHECK_EQ(first.neighbor_index(), std::size_t{0});
    CHECK_EQ(first.source_index(), std::size_t{2});
    CHECK_EQ(first.target_index(), std::size_t{0});

    auto post = graph.incident_begin(c);
    const auto previous = post++;
    CHECK_EQ(previous.neighbor_index(), std::size_t{0});
    CHECK_EQ(post.neighbor_index(), std::size_t{1});
    const auto next = post--;
    CHECK_EQ(next.neighbor_index(), std::size_t{1});
    CHECK_EQ(post.neighbor_index(), std::size_t{0});

    StringGraph::const_incident_edge_iterator converted = graph.incident_begin(c);
    CHECK(converted == graph.incident_begin(c));
    CHECK(graph.incident_begin(c) == converted);

    StringGraph::const_reverse_incident_edge_iterator converted_reverse = graph.incident_rbegin(c);
    CHECK(converted_reverse == graph.incident_rbegin(c));
    CHECK(graph.incident_rbegin(c) == converted_reverse);
    CHECK_EQ(*converted_reverse->first, std::string("C"));
    CHECK_EQ(*converted_reverse->second, std::string("D"));
}

TEST_CASE(Graph, IncidentEdgeIteratorForIsolatedVertexAndInvalidInput) {
    StringGraph graph = make_graph();
    const auto d = graph.find_vertex("D");
    const auto a = graph.find_vertex("A");

    const auto isolated = graph.add_vertex("E");
    CHECK(graph.incident_begin(isolated) == graph.incident_end(isolated));
    CHECK(graph.incident_rbegin(isolated) == graph.incident_rend(isolated));
    CHECK_THROW(--graph.incident_end(isolated), std::out_of_range);
    CHECK_THROW(*graph.incident_begin(isolated), std::out_of_range);

    CHECK_THROW(graph.incident_begin(graph.end()), lab4::VertexNotFoundException);

    StringGraph other;
    other.add_vertex("X");
    CHECK_THROW(graph.incident_begin(other.begin()), lab4::InvalidIteratorException);

    // Проверяем, что для вершины D перебор даёт ровно одно ребро.
    std::size_t count = 0;
    for (auto it = graph.incident_begin(d); it != graph.incident_end(d); ++it) {
        CHECK_EQ(*it->first, std::string("D"));
        ++count;
    }
    CHECK_EQ(count, std::size_t{1});

    // C соединена с A, B и D (последняя — через добавление E не меняется).
    CHECK_EQ(graph.degree(a), std::size_t{2});
}

TEST_CASE(Graph, IncidentEdgeIteratorAfterEdgeRemoval) {
    StringGraph graph = make_graph();
    const auto c = graph.find_vertex("C");
    const auto b = graph.find_vertex("B");

    auto incident = graph.incident_begin(c);
    CHECK_EQ(incident.neighbor_index(), std::size_t{0});

    graph.remove_edge(c, b);  // удаляем C-B

    CHECK_EQ(incident.neighbor_index(), std::size_t{0});  // C-A остаётся
    ++incident;                                           // C-B больше нет, следующий — C-D
    CHECK_EQ(incident.neighbor_index(), std::size_t{3});
    CHECK_EQ(*incident->first, std::string("C"));
    CHECK_EQ(*incident->second, std::string("D"));
}

// ============================================================================
// Итераторы смежных вершин.
// ============================================================================
TEST_CASE(Graph, AdjacentVertexIterator) {
    StringGraph graph = make_graph();
    const auto c = graph.find_vertex("C");

    std::vector<std::string> neighbors;
    for (auto it = graph.adjacent_begin(c); it != graph.adjacent_end(c); ++it) {
        neighbors.push_back(**it);
    }
    const std::vector<std::string> expected{"A", "B", "D"};
    CHECK_EQ(neighbors, expected);

    std::vector<std::string> backward;
    auto it = graph.adjacent_end(c);
    while (it != graph.adjacent_begin(c)) {
        --it;
        backward.push_back(**it);
    }
    const std::vector<std::string> expected_backward{"D", "B", "A"};
    CHECK_EQ(backward, expected_backward);

    std::vector<std::string> reversed;
    for (auto reverse_it = graph.adjacent_rbegin(c); reverse_it != graph.adjacent_rend(c); ++reverse_it) {
        reversed.push_back(**reverse_it);
    }
    CHECK_EQ(reversed, expected_backward);

    std::vector<std::string> constant_neighbors;
    for (auto constant_it = graph.adjacent_cbegin(c); constant_it != graph.adjacent_cend(c); ++constant_it) {
        constant_neighbors.push_back(**constant_it);
    }
    CHECK_EQ(constant_neighbors, expected);

    std::vector<std::string> constant_reversed;
    for (auto constant_it = graph.adjacent_crbegin(c); constant_it != graph.adjacent_crend(c); ++constant_it) {
        constant_reversed.push_back(**constant_it);
    }
    CHECK_EQ(constant_reversed, expected_backward);

    auto first = graph.adjacent_begin(c);
    CHECK_EQ(first.vertex_index(), std::size_t{2});
    CHECK_EQ(first.neighbor_index(), std::size_t{0});
    CHECK_EQ(first.index(), std::size_t{0});
    CHECK_EQ(first->index(), std::size_t{0});

    auto post = graph.adjacent_begin(c);
    const auto previous = post++;
    CHECK_EQ(previous.neighbor_index(), std::size_t{0});
    CHECK_EQ(post.neighbor_index(), std::size_t{1});
    const auto next = post--;
    CHECK_EQ(next.neighbor_index(), std::size_t{1});
    CHECK_EQ(post.neighbor_index(), std::size_t{0});

    StringGraph::const_adjacent_vertex_iterator converted = graph.adjacent_begin(c);
    CHECK(converted == graph.adjacent_begin(c));
    CHECK(graph.adjacent_begin(c) == converted);

    StringGraph::const_reverse_adjacent_vertex_iterator converted_reverse = graph.adjacent_rbegin(c);
    CHECK(converted_reverse == graph.adjacent_rbegin(c));
    CHECK(graph.adjacent_rbegin(c) == converted_reverse);
    CHECK_EQ(**converted_reverse, std::string("D"));
}

TEST_CASE(Graph, AdjacentVertexIteratorForIsolatedVertexAndInvalidInput) {
    StringGraph graph = make_graph();
    const auto isolated = graph.add_vertex("E");

    CHECK(graph.adjacent_begin(isolated) == graph.adjacent_end(isolated));
    CHECK(graph.adjacent_rbegin(isolated) == graph.adjacent_rend(isolated));
    CHECK_THROW(--graph.adjacent_end(isolated), std::out_of_range);
    CHECK_THROW(*graph.adjacent_begin(isolated), std::out_of_range);
    CHECK_THROW(graph.adjacent_begin(graph.end()), lab4::VertexNotFoundException);

    StringGraph other;
    other.add_vertex("X");
    CHECK_THROW(graph.adjacent_begin(other.begin()), lab4::InvalidIteratorException);
}

TEST_CASE(Graph, DefaultConstructedIteratorsThrow) {
    StringGraph::vertex_iterator vertex;
    StringGraph::edge_iterator edge;
    StringGraph::incident_edge_iterator incident;
    StringGraph::adjacent_vertex_iterator adjacent;

    CHECK_THROW(*vertex, std::out_of_range);
    CHECK_THROW(*edge, std::out_of_range);
    CHECK_THROW(*incident, std::out_of_range);
    CHECK_THROW(*adjacent, std::out_of_range);

    CHECK_THROW(++vertex, std::out_of_range);
    CHECK_THROW(++edge, std::out_of_range);
    CHECK_THROW(++incident, std::out_of_range);
    CHECK_THROW(++adjacent, std::out_of_range);

    CHECK_THROW(--vertex, std::out_of_range);
    CHECK_THROW(--edge, std::out_of_range);
    CHECK_THROW(--incident, std::out_of_range);
    CHECK_THROW(--adjacent, std::out_of_range);
}

// ============================================================================
// Пользовательские типы и целочисленный граф.
// ============================================================================
TEST_CASE(Graph, IntegerGraphAndConstIteration) {
    lab4::UndirectedGraph<int> graph;
    const auto ten = graph.add_vertex(10);
    const auto twenty = graph.add_vertex(20);
    const auto thirty = graph.add_vertex(30);
    graph.add_edge(ten, twenty);
    graph.add_edge(twenty, thirty);

    const lab4::UndirectedGraph<int>& constant_graph = graph;
    std::vector<int> values;
    for (auto it = constant_graph.begin(); it != constant_graph.end(); ++it) {
        values.push_back(*it);
    }
    const std::vector<int> expected{10, 20, 30};
    CHECK_EQ(values, expected);

    CHECK_EQ(constant_graph.degree(constant_graph.begin()), std::size_t{1});
    CHECK_EQ(constant_graph.edge_count(), std::size_t{2});
    CHECK(constant_graph.contains_vertex(20));
    CHECK_THROW(graph.add_edge(constant_graph.begin(), constant_graph.end()),
                lab4::VertexNotFoundException);
}

TEST_CASE(Graph, StudentGraphCustomType) {
    lab4::UndirectedGraph<lab4::Student> graph;
    const auto anna = graph.add_vertex(lab4::Student("Анна", 1, 4.5));
    const auto boris = graph.add_vertex(lab4::Student("Борис", 1, 4.0));
    const auto vera = graph.add_vertex(lab4::Student("Вера", 2, 4.9));

    graph.add_edge(anna, boris);
    graph.add_edge(boris, vera);

    CHECK_EQ(graph.vertex_count(), std::size_t{3});
    CHECK_EQ(graph.edge_count(), std::size_t{2});
    CHECK_EQ(graph.degree(boris), std::size_t{2});
    CHECK(graph.contains_edge(anna, boris));
    CHECK_FALSE(graph.contains_edge(anna, vera));

    std::vector<std::string> names;
    for (const auto& student : graph) {
        names.push_back(student.name());
    }
    const std::vector<std::string> expected{"Анна", "Борис", "Вера"};
    CHECK_EQ(names, expected);
}
