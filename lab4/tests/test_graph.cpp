#include <gtest/gtest.h>

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "graph.hpp"

using lab4::Graph;
using lab4::GraphError;
using Edge = std::pair<std::size_t, std::size_t>;

namespace {

// Builds a triangle: vertices 0-a, 1-b, 2-c, edges a-b, b-c, c-a.
Graph<std::string> makeTriangle() {
    Graph<std::string> graph;
    const auto a = graph.add_vertex("a");
    const auto b = graph.add_vertex("b");
    const auto c = graph.add_vertex("c");
    graph.add_edge(a, b);
    graph.add_edge(b, c);
    graph.add_edge(c, a);
    return graph;
}

std::vector<std::size_t> collectIds(const Graph<std::string>& graph) {
    std::vector<std::size_t> ids;
    for (auto it = graph.vertex_begin(); it != graph.vertex_end(); ++it) {
        ids.push_back((*it).first);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

std::vector<Edge> collectEdges(const Graph<std::string>& graph) {
    std::vector<Edge> edges;
    for (auto it = graph.edge_begin(); it != graph.edge_end(); ++it) {
        edges.push_back(*it);
    }
    return edges;
}

}  // namespace

// ------------------------------ basic state --------------------------------

TEST(GraphTest, DefaultConstructorCreatesEmptyGraph) {
    Graph<int> graph;
    EXPECT_TRUE(graph.empty());
    EXPECT_EQ(graph.vertex_count(), 0u);
    EXPECT_EQ(graph.edge_count(), 0u);
}

TEST(GraphTest, ClearResetsEverything) {
    Graph<std::string> graph = makeTriangle();
    graph.clear();
    EXPECT_TRUE(graph.empty());
    EXPECT_EQ(graph.vertex_count(), 0u);
    EXPECT_EQ(graph.edge_count(), 0u);
}

// ------------------------------- lookups -----------------------------------

TEST(GraphTest, ContainsVertexAndHasEdge) {
    Graph<std::string> graph = makeTriangle();
    EXPECT_TRUE(graph.contains_vertex(0));
    EXPECT_TRUE(graph.contains_vertex(2));
    EXPECT_FALSE(graph.contains_vertex(3));
    EXPECT_TRUE(graph.has_edge(0, 1));
    EXPECT_TRUE(graph.has_edge(1, 0));  // undirected
    EXPECT_TRUE(graph.has_edge(1, 2));
    EXPECT_TRUE(graph.has_edge(2, 0));
}

TEST(GraphTest, CountsAndDegrees) {
    Graph<std::string> graph = makeTriangle();
    EXPECT_EQ(graph.vertex_count(), 3u);
    EXPECT_EQ(graph.edge_count(), 3u);
    EXPECT_EQ(graph.degree(0), 2u);
    EXPECT_EQ(graph.degree(1), 2u);
    EXPECT_EQ(graph.degree(2), 2u);
    EXPECT_EQ(graph.edge_degree(0, 1), 2u);
}

TEST(GraphTest, VertexValueAccess) {
    Graph<std::string> graph = makeTriangle();
    EXPECT_EQ(graph.vertex_value(0), "a");
    EXPECT_EQ(graph.vertex_value(2), "c");
}

// ------------------------------- mutation ----------------------------------

TEST(GraphTest, AddVertexReturnsIncreasingIds) {
    Graph<int> graph;
    const auto first = graph.add_vertex(10);
    const auto second = graph.add_vertex(20);
    EXPECT_EQ(first, 0u);
    EXPECT_EQ(second, 1u);
    EXPECT_EQ(graph.vertex_value(first), 10);
}

TEST(GraphTest, AddDuplicateEdgeThrows) {
    Graph<int> graph;
    graph.add_vertex(1);
    graph.add_vertex(2);
    graph.add_edge(0, 1);
    EXPECT_THROW(graph.add_edge(0, 1), GraphError);
    EXPECT_THROW(graph.add_edge(1, 0), GraphError);
}

TEST(GraphTest, AddEdgeWithUnknownVertexThrows) {
    Graph<int> graph;
    graph.add_vertex(1);
    EXPECT_THROW(graph.add_edge(0, 5), GraphError);
    EXPECT_THROW(graph.add_edge(5, 0), GraphError);
}

TEST(GraphTest, SelfLoopThrows) {
    Graph<int> graph;
    graph.add_vertex(1);
    EXPECT_THROW(graph.add_edge(0, 0), GraphError);
}

TEST(GraphTest, RemoveVertexRemovesIncidentEdges) {
    Graph<std::string> graph = makeTriangle();
    graph.remove_vertex(1);
    EXPECT_EQ(graph.vertex_count(), 2u);
    EXPECT_EQ(graph.edge_count(), 1u);
    EXPECT_TRUE(graph.has_edge(0, 2));
    EXPECT_FALSE(graph.contains_vertex(1));
}

TEST(GraphTest, RemoveUnknownVertexThrows) {
    Graph<int> graph;
    EXPECT_THROW(graph.remove_vertex(0), GraphError);
}

TEST(GraphTest, RemoveEdgeAndMissingEdgeThrows) {
    Graph<std::string> graph = makeTriangle();
    graph.remove_edge(0, 1);
    EXPECT_EQ(graph.edge_count(), 2u);
    EXPECT_FALSE(graph.has_edge(0, 1));
    EXPECT_THROW(graph.remove_edge(0, 1), GraphError);
}

TEST(GraphTest, DegreeOfMissingVertexThrows) {
    Graph<int> graph;
    EXPECT_THROW(graph.degree(0), GraphError);
    EXPECT_THROW(graph.edge_degree(0, 1), GraphError);
}

TEST(GraphTest, CopyConstructorIsDeep) {
    Graph<std::string> original = makeTriangle();
    Graph<std::string> copy(original);
    copy.remove_vertex(0);
    EXPECT_EQ(original.vertex_count(), 3u);
    EXPECT_EQ(copy.vertex_count(), 2u);
    EXPECT_TRUE(copy != original);
}

TEST(GraphTest, CopyAssignmentCopiesState) {
    Graph<std::string> original = makeTriangle();
    Graph<std::string> assigned;
    assigned = original;
    EXPECT_EQ(assigned.vertex_count(), 3u);
    EXPECT_EQ(assigned.edge_count(), 3u);
    EXPECT_TRUE(assigned == original);
}

TEST(GraphTest, Comparisons) {
    Graph<std::string> small;
    small.add_vertex("x");
    Graph<std::string> same = small;
    Graph<std::string> bigger = makeTriangle();
    EXPECT_TRUE(small == same);
    EXPECT_FALSE(small != same);
    EXPECT_TRUE(small < bigger);
    EXPECT_TRUE(bigger > small);
    EXPECT_TRUE(small <= same);
    EXPECT_TRUE(small >= same);
    EXPECT_FALSE(small >= bigger);
}

TEST(GraphTest, Swap) {
    Graph<int> a;
    a.add_vertex(1);
    Graph<int> b;
    b.add_vertex(1);
    b.add_vertex(2);
    a.swap(b);
    EXPECT_EQ(a.vertex_count(), 2u);
    EXPECT_EQ(b.vertex_count(), 1u);
}

// ------------------------------- iterators ---------------------------------

TEST(GraphTest, VertexIterationCoversAllVertices) {
    Graph<std::string> graph = makeTriangle();
    const std::vector<std::size_t> ids = collectIds(graph);
    EXPECT_EQ(ids, (std::vector<std::size_t>{0, 1, 2}));
    // Values travel with the ids.
    auto it = graph.vertex_begin();
    EXPECT_EQ((*it).second, "a");
}

TEST(GraphTest, VertexIteratorSupportsPostfix) {
    Graph<std::string> graph = makeTriangle();
    auto it = graph.vertex_begin();
    auto copy = it++;
    EXPECT_EQ((*copy).first, 0u);
    EXPECT_EQ((*it).first, 1u);
}

TEST(GraphTest, VertexIteratorSupportsDecrement) {
    Graph<std::string> graph = makeTriangle();
    auto it = graph.vertex_end();
    --it;
    EXPECT_EQ((*it).first, 2u);
    it--;
    EXPECT_EQ((*it).first, 1u);
}

TEST(GraphTest, ReverseVertexIteration) {
    Graph<std::string> graph = makeTriangle();
    std::vector<std::size_t> ids;
    for (auto it = graph.vertex_rbegin(); it != graph.vertex_rend(); ++it) {
        ids.push_back((*it).first);
    }
    EXPECT_EQ(ids, (std::vector<std::size_t>{2, 1, 0}));
}

TEST(GraphTest, EdgeIterationIsOrdered) {
    Graph<std::string> graph = makeTriangle();
    const std::vector<Edge> edges = collectEdges(graph);
    ASSERT_EQ(edges.size(), 3u);
    EXPECT_TRUE(std::is_sorted(edges.begin(), edges.end()));
    EXPECT_EQ(edges[0], Edge(0, 1));
    EXPECT_EQ(edges[1], Edge(0, 2));
    EXPECT_EQ(edges[2], Edge(1, 2));
}

TEST(GraphTest, ReverseEdgeIteration) {
    Graph<std::string> graph = makeTriangle();
    std::vector<Edge> edges;
    for (auto it = graph.edge_rbegin(); it != graph.edge_rend(); ++it) {
        edges.push_back(*it);
    }
    ASSERT_EQ(edges.size(), 3u);
    EXPECT_TRUE(std::is_sorted(edges.rbegin(), edges.rend()));
    EXPECT_EQ(edges.front(), Edge(1, 2));
}

TEST(GraphTest, IncidentEdgesOfVertex) {
    Graph<std::string> graph = makeTriangle();
    auto range = graph.incident_edges(0);
    std::vector<Edge> edges;
    for (auto it = range.first; it != range.second; ++it) {
        edges.push_back(*it);
    }
    ASSERT_EQ(edges.size(), 2u);
    EXPECT_EQ(edges[0], Edge(0, 1));
    EXPECT_EQ(edges[1], Edge(0, 2));
}

TEST(GraphTest, AdjacentVerticesOfVertex) {
    Graph<std::string> graph = makeTriangle();
    auto range = graph.adjacent_vertices(1);
    std::vector<std::size_t> neighbors;
    for (auto it = range.first; it != range.second; ++it) {
        neighbors.push_back(*it);
    }
    EXPECT_EQ(neighbors, (std::vector<std::size_t>{0, 2}));
}

TEST(GraphTest, IncidentAndAdjacentOnUnknownVertexThrow) {
    Graph<int> graph;
    graph.add_vertex(1);
    EXPECT_THROW(graph.incident_edges(9), GraphError);
    EXPECT_THROW(graph.adjacent_vertices(9), GraphError);
}

TEST(GraphTest, RemoveVertexViaIterator) {
    Graph<std::string> graph = makeTriangle();
    auto it = graph.vertex_begin();
    ++it;  // points at vertex 1
    graph.remove_vertex(it);
    EXPECT_FALSE(graph.contains_vertex(1));
    EXPECT_EQ(graph.edge_count(), 1u);
}

TEST(GraphTest, RemoveEdgeViaIterator) {
    Graph<std::string> graph = makeTriangle();
    auto it = graph.edge_begin();
    graph.remove_edge(it);
    EXPECT_EQ(graph.edge_count(), 2u);
    EXPECT_FALSE(graph.has_edge(0, 1));
}

TEST(GraphTest, RemoveViaEndIteratorThrows) {
    Graph<std::string> graph = makeTriangle();
    auto vit = graph.vertex_end();
    EXPECT_THROW(graph.remove_vertex(vit), GraphError);
    auto eit = graph.edge_end();
    EXPECT_THROW(graph.remove_edge(eit), GraphError);
}

TEST(GraphTest, IteratorInvalidatedByMutationThrows) {
    Graph<std::string> graph = makeTriangle();
    auto it = graph.vertex_begin();
    graph.add_vertex("new");
    EXPECT_THROW(*it, GraphError);
    auto eit = graph.edge_begin();
    graph.add_vertex("another");
    EXPECT_THROW(*eit, GraphError);
}

TEST(GraphTest, DereferencingEndIteratorThrows) {
    Graph<std::string> graph = makeTriangle();
    auto vit = graph.vertex_end();
    EXPECT_THROW(*vit, GraphError);
    auto eit = graph.edge_end();
    EXPECT_THROW(*eit, GraphError);
}

// --------------------------- stream output ---------------------------------

TEST(GraphTest, StreamOutputUsesIterators) {
    Graph<std::string> graph = makeTriangle();
    std::ostringstream out;
    out << graph;
    const std::string text = out.str();
    EXPECT_NE(text.find("a"), std::string::npos);
    EXPECT_NE(text.find("0-1"), std::string::npos);
    EXPECT_NE(text.find("1-2"), std::string::npos);
}

// -------------------- branch coverage: iterator and error paths -------------

TEST(GraphTest, HasEdgeWithUnknownVertexThrows) {
    Graph<std::string> graph = makeTriangle();
    EXPECT_THROW(graph.has_edge(0, 9), GraphError);
    EXPECT_THROW(graph.has_edge(9, 0), GraphError);
}

TEST(GraphTest, VertexValueOfUnknownVertexThrows) {
    Graph<std::string> graph = makeTriangle();
    EXPECT_THROW(graph.vertex_value(9), GraphError);
}

TEST(GraphTest, VertexIteratorWalksBackPastBeginAndForwardAgain) {
    Graph<std::string> graph = makeTriangle();
    auto it = graph.vertex_end();
    --it;
    EXPECT_EQ((*it).first, 2u);
    --it;
    EXPECT_EQ((*it).first, 1u);
    --it;
    EXPECT_EQ((*it).first, 0u);
    --it;  // rend position
    EXPECT_THROW(*it, GraphError);
    ++it;  // back to the first vertex
    EXPECT_EQ((*it).first, 0u);
}

TEST(GraphTest, EdgeIteratorWalksBackPastBeginAndForwardAgain) {
    Graph<std::string> graph = makeTriangle();
    auto it = graph.edge_end();
    --it;
    EXPECT_EQ(*it, Edge(1, 2));
    --it;
    EXPECT_EQ(*it, Edge(0, 2));
    --it;
    EXPECT_EQ(*it, Edge(0, 1));
    --it;  // rend position
    EXPECT_THROW(*it, GraphError);
    ++it;  // back to the first edge
    EXPECT_EQ(*it, Edge(0, 1));
}

TEST(GraphTest, IncidentEdgeIteratorsTraverseBothDirections) {
    Graph<std::string> graph = makeTriangle();
    auto incident = graph.incident_edges(1);
    std::vector<Edge> forward;
    for (auto it = incident.first; it != incident.second; ++it) {
        forward.push_back(*it);
    }
    EXPECT_EQ(forward, (std::vector<Edge>{{0, 1}, {1, 2}}));
    std::vector<Edge> backward;
    auto last = incident.second;
    for (--last;; --last) {
        backward.push_back(*last);
        if (last == incident.first) {
            break;
        }
    }
    EXPECT_EQ(backward, (std::vector<Edge>{{1, 2}, {0, 1}}));
    EXPECT_THROW(*incident.second, GraphError);
}

TEST(GraphTest, AdjacentIteratorsTraverseBothDirections) {
    Graph<std::string> graph = makeTriangle();
    auto adjacent = graph.adjacent_vertices(0);
    std::vector<std::size_t> forward;
    for (auto it = adjacent.first; it != adjacent.second; ++it) {
        forward.push_back(*it);
    }
    EXPECT_EQ(forward, (std::vector<std::size_t>{1, 2}));
    auto last = adjacent.second;
    --last;
    EXPECT_EQ(*last, 2u);
    --last;
    EXPECT_EQ(*last, 1u);
    auto before = adjacent.first;
    --before;
    EXPECT_THROW(*before, GraphError);
    ++before;
    EXPECT_EQ(*before, 1u);
    EXPECT_THROW(*adjacent.second, GraphError);
}

TEST(GraphTest, IsolatedVertexHasEmptyRanges) {
    Graph<int> graph;
    graph.add_vertex(1);
    graph.add_vertex(2);
    auto adjacent = graph.adjacent_vertices(0);
    EXPECT_TRUE(adjacent.first == adjacent.second);
    auto incident = graph.incident_edges(0);
    EXPECT_TRUE(incident.first == incident.second);
}

TEST(GraphTest, RemoveVertexViaReversedOrForeignIteratorThrows) {
    Graph<std::string> graph = makeTriangle();
    auto reversed = graph.vertex_rbegin();
    EXPECT_THROW(graph.remove_vertex(reversed), GraphError);
    Graph<std::string> other = makeTriangle();
    auto foreign = other.vertex_begin();
    EXPECT_THROW(graph.remove_vertex(foreign), GraphError);
}

TEST(GraphTest, RemoveEdgeViaForeignIteratorThrows) {
    Graph<std::string> graph = makeTriangle();
    Graph<std::string> other = makeTriangle();
    auto foreign = other.edge_begin();
    EXPECT_THROW(graph.remove_edge(foreign), GraphError);
}

TEST(GraphTest, SwapEmptyGraphsStaysEmpty) {
    Graph<int> a;
    Graph<int> b;
    a.swap(b);
    EXPECT_TRUE(a.empty());
    EXPECT_TRUE(b.empty());
}

TEST(GraphTest, EmptyGraphsCompareEqual) {
    Graph<int> a;
    Graph<int> b;
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
    EXPECT_FALSE(a < b);
    EXPECT_TRUE(a <= b);
    EXPECT_TRUE(a >= b);
    EXPECT_FALSE(a > b);
}

TEST(GraphTest, ErrorMessagesCarryTheOperationName) {
    Graph<int> graph;
    bool caught = false;
    try {
        graph.degree(5);
        FAIL() << "degree on an empty graph must throw";
    } catch (const GraphError& error) {
        caught = true;
        EXPECT_NE(std::string(error.what()).find("degree"), std::string::npos);
    }
    EXPECT_TRUE(caught);
}
