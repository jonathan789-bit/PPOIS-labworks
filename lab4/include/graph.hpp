#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace lab4 {

// ---------------------------------------------------------------------------
// Graph<T>: an undirected graph container storing a value of type T at every
// vertex. Internally the graph keeps an ordered list of edges (variant 2.1.9):
// a vector of vertex pairs sorted lexicographically. The representation is
// private; clients interact only through methods and iterators.
//
// Vertices are addressed by stable numeric identifiers (VertexId) returned
// from add_vertex(), so values of type T do not need to be unique.
//
// Iterators are bidirectional. Like std::set iterators, they expose the
// stored data as read-only, so each iterator type serves as both its own
// iterator and const_iterator. Mutating the graph invalidates iterators that
// point into graph storage; using them afterwards throws GraphError.
// ---------------------------------------------------------------------------
class GraphError : public std::runtime_error {
public:
    explicit GraphError(const std::string& message)
        : std::runtime_error(message) {}
};

template <typename T>
class Graph {
public:
    using value_type = T;
    using size_type = std::size_t;
    using vertex_id = std::size_t;
    using edge_descriptor = std::pair<vertex_id, vertex_id>;

    class VertexIterator;
    class EdgeIterator;
    class IdIterator;

    using vertex_iterator = VertexIterator;
    using const_vertex_iterator = VertexIterator;
    using edge_iterator = EdgeIterator;
    using const_edge_iterator = EdgeIterator;

    Graph() = default;
    Graph(const Graph& other) = default;
    Graph& operator=(const Graph& other) = default;
    ~Graph() = default;

    // --- state ------------------------------------------------------------
    bool empty() const { return vertices_.empty(); }
    void clear() {
        vertices_.clear();
        edges_.clear();
        next_id_ = 0;
        ++version_;
    }

    // --- comparisons -------------------------------------------------------
    bool operator==(const Graph& other) const {
        return vertices_ == other.vertices_ && edges_ == other.edges_;
    }
    bool operator!=(const Graph& other) const { return !(*this == other); }
    bool operator<(const Graph& other) const {
        if (vertices_ != other.vertices_) {
            return vertices_ < other.vertices_;
        }
        return edges_ < other.edges_;
    }
    bool operator>(const Graph& other) const { return other < *this; }
    bool operator<=(const Graph& other) const { return !(other < *this); }
    bool operator>=(const Graph& other) const { return !(*this < other); }

    void swap(Graph& other) {
        vertices_.swap(other.vertices_);
        edges_.swap(other.edges_);
        std::swap(next_id_, other.next_id_);
        ++version_;
        ++other.version_;
    }

    // --- lookups -----------------------------------------------------------
    bool contains_vertex(vertex_id id) const {
        return std::any_of(vertices_.begin(), vertices_.end(),
                           [id](const VertexEntry& v) { return v.id == id; });
    }

    bool has_edge(vertex_id a, vertex_id b) const {
        require_vertex(a, "has_edge: unknown vertex");
        require_vertex(b, "has_edge: unknown vertex");
        return find_edge(canonical(a, b)) != edges_.end();
    }

    size_type vertex_count() const { return vertices_.size(); }
    size_type edge_count() const { return edges_.size(); }

    // Degree of a vertex: the number of incident edge endpoints, so a
    // self-loop would count twice.
    size_type degree(vertex_id id) const {
        require_vertex(id, "degree: unknown vertex");
        size_type result = 0;
        for (const auto& edge : edges_) {
            if (edge.first == id) {
                result += (edge.second == id) ? 2 : 1;
            } else if (edge.second == id) {
                ++result;
            }
        }
        return result;
    }

    // Degree of an edge: for an undirected graph always 2.
    size_type edge_degree(vertex_id a, vertex_id b) const {
        if (!has_edge(a, b)) {
            throw GraphError("edge_degree: edge does not exist");
        }
        return 2;
    }

    const T& vertex_value(vertex_id id) const {
        auto it = find_vertex(id);
        if (it == vertices_.end()) {
            throw GraphError("vertex_value: unknown vertex");
        }
        return it->value;
    }

    // --- mutation ----------------------------------------------------------
    vertex_id add_vertex(const T& value) {
        const vertex_id id = next_id_++;
        vertices_.push_back(VertexEntry{id, value});
        std::sort(vertices_.begin(), vertices_.end(),
                  [](const VertexEntry& a, const VertexEntry& b) {
                      return a.id < b.id;
                  });
        ++version_;
        return id;
    }

    void add_edge(vertex_id a, vertex_id b) {
        require_vertex(a, "add_edge: unknown vertex");
        require_vertex(b, "add_edge: unknown vertex");
        if (a == b) {
            throw GraphError("add_edge: self-loops are not supported");
        }
        const edge_descriptor key = canonical(a, b);
        if (find_edge(key) != edges_.end()) {
            throw GraphError("add_edge: edge already exists");
        }
        edges_.push_back(key);
        std::sort(edges_.begin(), edges_.end());
        ++version_;
    }

    void remove_vertex(vertex_id id) {
        auto it = find_vertex(id);
        if (it == vertices_.end()) {
            throw GraphError("remove_vertex: unknown vertex");
        }
        vertices_.erase(it);
        edges_.erase(std::remove_if(edges_.begin(), edges_.end(),
                                    [id](const edge_descriptor& e) {
                                        return e.first == id ||
                                               e.second == id;
                                    }),
                     edges_.end());
        ++version_;
    }

    void remove_edge(vertex_id a, vertex_id b) {
        auto it = find_edge(canonical(a, b));
        if (it == edges_.end()) {
            throw GraphError("remove_edge: edge does not exist");
        }
        edges_.erase(it);
        ++version_;
    }

    // --- traversal: all vertices / all edges -------------------------------
    VertexIterator vertex_begin() const { return VertexIterator(this, 0); }
    VertexIterator vertex_end() const {
        return VertexIterator(this, vertices_.size());
    }
    VertexIterator vertex_rbegin() const {
        return VertexIterator(this, vertices_.size() - 1, true);
    }
    VertexIterator vertex_rend() const {
        return VertexIterator(this, static_cast<size_type>(-1), true);
    }

    EdgeIterator edge_begin() const { return EdgeIterator(this, 0); }
    EdgeIterator edge_end() const {
        return EdgeIterator(this, edges_.size());
    }
    EdgeIterator edge_rbegin() const {
        return EdgeIterator(this, edges_.size() - 1, true);
    }
    EdgeIterator edge_rend() const {
        return EdgeIterator(this, static_cast<size_type>(-1), true);
    }

    // --- traversal: incident edges / adjacent vertices ---------------------
    // These iterate over a snapshot taken at creation time, so they stay
    // valid across mutations of the graph itself.
    std::pair<EdgeIterator, EdgeIterator> incident_edges(
        vertex_id id) const {
        require_vertex(id, "incident_edges: unknown vertex");
        auto snapshot = std::make_shared<std::vector<edge_descriptor>>();
        for (const auto& edge : edges_) {
            if (edge.first == id || edge.second == id) {
                snapshot->push_back(edge);
            }
        }
        return {EdgeIterator(snapshot, 0),
                EdgeIterator(snapshot, snapshot->size())};
    }

    std::pair<IdIterator, IdIterator> adjacent_vertices(
        vertex_id id) const {
        require_vertex(id, "adjacent_vertices: unknown vertex");
        auto snapshot = std::make_shared<std::vector<vertex_id>>();
        for (const auto& edge : edges_) {
            if (edge.first == id && edge.second != id) {
                snapshot->push_back(edge.second);
            } else if (edge.second == id && edge.first != id) {
                snapshot->push_back(edge.first);
            }
        }
        return {IdIterator(snapshot, 0),
                IdIterator(snapshot, snapshot->size())};
    }

    // --- removal via iterators ---------------------------------------------
    void remove_vertex(VertexIterator& it) {
        if (it.owner_ != this || it.reversed_ || it.at_end_) {
            throw GraphError("remove_vertex: iterator is not dereferenceable");
        }
        const vertex_id id = vertices_[it.index_].id;
        remove_vertex(id);
    }

    void remove_edge(EdgeIterator& it) {
        if (it.owner_ != this || it.reversed_ || it.at_end_) {
            throw GraphError("remove_edge: iterator is not dereferenceable");
        }
        const edge_descriptor edge = edges_[it.index_];
        remove_edge(edge.first, edge.second);
    }

    // --- textual representation --------------------------------------------
    friend std::ostream& operator<<(std::ostream& out, const Graph& graph) {
        out << "Graph(vertices = ";
        std::for_each(graph.vertex_begin(), graph.vertex_end(),
                      [&out](const std::pair<vertex_id, T>& vertex) {
                          out << "(" << vertex.first << ": "
                              << vertex.second << ") ";
                      });
        out << "; edges = ";
        std::for_each(graph.edge_begin(), graph.edge_end(),
                      [&out](const edge_descriptor& edge) {
                          out << edge.first << "-" << edge.second << " ";
                      });
        out << ")";
        return out;
    }

    // --- iterators ----------------------------------------------------------
    // Iterates over (vertex id, value) pairs.
    class VertexIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = std::pair<vertex_id, T>;
        using reference = value_type;
        using pointer = void;
        using difference_type = std::ptrdiff_t;

        reference operator*() const {
            check_alive();
            const VertexEntry& entry = owner_->vertices_[index_];
            return {entry.id, entry.value};
        }
        VertexIterator& operator++() {
            step(1);
            return *this;
        }
        VertexIterator operator++(int) {
            VertexIterator copy = *this;
            step(1);
            return copy;
        }
        VertexIterator& operator--() {
            step(-1);
            return *this;
        }
        VertexIterator operator--(int) {
            VertexIterator copy = *this;
            step(-1);
            return copy;
        }
        bool operator==(const VertexIterator& other) const {
            return same_position(other);
        }
        bool operator!=(const VertexIterator& other) const {
            return !same_position(other);
        }

    private:
        friend class Graph;

        VertexIterator(const Graph* owner, size_type index,
                       bool reversed = false)
            : owner_(owner), index_(index), version_(owner->version_),
              reversed_(reversed),
              at_end_(owner->vertices_.empty() ||
                      index >= owner->vertices_.size()) {
            if (reversed && !owner->vertices_.empty() &&
                index != static_cast<size_type>(-1)) {
                at_end_ = false;
            }
        }

        void check_alive() const {
            if (owner_ == nullptr) {
                throw GraphError("iterator is not attached to a graph");
            }
            if (version_ != owner_->version_) {
                throw GraphError("iterator invalidated by graph mutation");
            }
            if (at_end_) {
                throw GraphError("cannot dereference end iterator");
            }
        }

        void step(int direction) {
            // Stepping away from end()/rend() is legal for a bidirectional
            // iterator, so only owner and version are validated here;
            // operator* additionally rejects the end position.
            if (owner_ == nullptr) {
                throw GraphError("iterator is not attached to a graph");
            }
            if (version_ != owner_->version_) {
                throw GraphError("iterator invalidated by graph mutation");
            }
            const long long next = static_cast<long long>(index_) +
                                   (reversed_ ? -direction : direction);
            const long long size =
                static_cast<long long>(owner_->vertices_.size());
            if (next < 0 || next >= size) {
                index_ = (next < 0) ? static_cast<size_type>(-1)
                                    : owner_->vertices_.size();
                at_end_ = true;
            } else {
                index_ = static_cast<size_type>(next);
                at_end_ = false;
            }
        }

        bool same_position(const VertexIterator& other) const {
            return owner_ == other.owner_ && index_ == other.index_ &&
                   at_end_ == other.at_end_;
        }

        const Graph* owner_ = nullptr;
        size_type index_ = 0;
        size_type version_ = 0;
        bool reversed_ = false;
        bool at_end_ = false;
    };

    // Iterates over edge descriptors (vertex id pairs).
    class EdgeIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = edge_descriptor;
        using reference = edge_descriptor;
        using pointer = void;
        using difference_type = std::ptrdiff_t;

        reference operator*() const {
            if (snapshot_ == nullptr) {
                check_alive();
                return owner_->edges_[index_];
            }
            if (at_end_) {
                throw GraphError("cannot dereference end iterator");
            }
            return (*snapshot_)[index_];
        }
        EdgeIterator& operator++() {
            step(1);
            return *this;
        }
        EdgeIterator operator++(int) {
            EdgeIterator copy = *this;
            step(1);
            return copy;
        }
        EdgeIterator& operator--() {
            step(-1);
            return *this;
        }
        EdgeIterator operator--(int) {
            EdgeIterator copy = *this;
            step(-1);
            return copy;
        }
        bool operator==(const EdgeIterator& other) const {
            return same_position(other);
        }
        bool operator!=(const EdgeIterator& other) const {
            return !same_position(other);
        }

    private:
        friend class Graph;

        EdgeIterator(const Graph* owner, size_type index,
                     bool reversed = false)
            : owner_(owner), index_(index), version_(owner->version_),
              reversed_(reversed),
              at_end_(index >= owner->edges_.size()) {}

        EdgeIterator(std::shared_ptr<std::vector<edge_descriptor>> snapshot,
                     size_type index)
            : snapshot_(std::move(snapshot)), index_(index),
              reversed_(false),
              at_end_(index >= snapshot_->size()) {}

        void check_alive() const {
            if (owner_ == nullptr) {
                throw GraphError("iterator is not attached to a graph");
            }
            if (version_ != owner_->version_) {
                throw GraphError("iterator invalidated by graph mutation");
            }
            if (at_end_) {
                throw GraphError("cannot dereference end iterator");
            }
        }

        void step(int direction) {
            const long long size = static_cast<long long>(
                snapshot_ ? snapshot_->size() : owner_->edges_.size());
            const long long next = static_cast<long long>(index_) +
                                   (reversed_ ? -direction : direction);
            if (next < 0 || next >= size) {
                index_ = (next < 0) ? static_cast<size_type>(-1)
                                    : static_cast<size_type>(size);
                at_end_ = true;
                return;
            }
            index_ = static_cast<size_type>(next);
            at_end_ = false;
        }

        bool same_position(const EdgeIterator& other) const {
            return snapshot_ == other.snapshot_ && index_ == other.index_ &&
                   at_end_ == other.at_end_;
        }

        const Graph* owner_ = nullptr;
        std::shared_ptr<std::vector<edge_descriptor>> snapshot_;
        size_type index_ = 0;
        size_type version_ = 0;
        bool reversed_ = false;
        bool at_end_ = false;
    };

    // Iterates over plain vertex identifiers (adjacency snapshots).
    class IdIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = vertex_id;
        using reference = vertex_id;
        using pointer = void;
        using difference_type = std::ptrdiff_t;

        reference operator*() const {
            if (at_end_) {
                throw GraphError("cannot dereference end iterator");
            }
            return (*snapshot_)[index_];
        }
        IdIterator& operator++() {
            step(1);
            return *this;
        }
        IdIterator operator++(int) {
            IdIterator copy = *this;
            step(1);
            return copy;
        }
        IdIterator& operator--() {
            step(-1);
            return *this;
        }
        IdIterator operator--(int) {
            IdIterator copy = *this;
            step(-1);
            return copy;
        }
        bool operator==(const IdIterator& other) const {
            return snapshot_ == other.snapshot_ && index_ == other.index_ &&
                   at_end_ == other.at_end_;
        }
        bool operator!=(const IdIterator& other) const {
            return !(*this == other);
        }

    private:
        friend class Graph;

        IdIterator(std::shared_ptr<std::vector<vertex_id>> snapshot,
                   size_type index)
            : snapshot_(std::move(snapshot)), index_(index),
              at_end_(index >= snapshot_->size()) {}

        void step(int direction) {
            const long long size =
                static_cast<long long>(snapshot_->size());
            const long long next = static_cast<long long>(index_) + direction;
            if (next < 0 || next >= size) {
                index_ = (next < 0) ? static_cast<size_type>(-1)
                                    : static_cast<size_type>(size);
                at_end_ = true;
                return;
            }
            index_ = static_cast<size_type>(next);
            at_end_ = false;
        }

        std::shared_ptr<std::vector<vertex_id>> snapshot_;
        size_type index_ = 0;
        bool at_end_ = false;
    };

private:
    struct VertexEntry {
        vertex_id id;
        T value;

        bool operator==(const VertexEntry& other) const {
            return id == other.id && value == other.value;
        }
        bool operator<(const VertexEntry& other) const {
            return id < other.id;
        }
    };

    using EdgeList = std::vector<edge_descriptor>;

    static edge_descriptor canonical(vertex_id a, vertex_id b) {
        return (a <= b) ? edge_descriptor{a, b} : edge_descriptor{b, a};
    }

    typename std::vector<VertexEntry>::const_iterator find_vertex(
        vertex_id id) const {
        return std::find_if(vertices_.begin(), vertices_.end(),
                            [id](const VertexEntry& v) {
                                return v.id == id;
                            });
    }

    typename EdgeList::const_iterator find_edge(
        const edge_descriptor& key) const {
        return std::find(edges_.begin(), edges_.end(), key);
    }

    void require_vertex(vertex_id id, const std::string& context) const {
        if (!contains_vertex(id)) {
            throw GraphError(context + ": vertex " + std::to_string(id) +
                             " not found");
        }
    }

    std::vector<VertexEntry> vertices_;
    EdgeList edges_;  // ordered (sorted) edge list
    vertex_id next_id_ = 0;
    size_type version_ = 0;
};

}  // namespace lab4
