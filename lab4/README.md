# Lab 4: Generic Programming — Sorting and Containers

Variant 9: **Library sort + Spreadsort** (Task 1) and **undirected graph with ordered edge lists** (Task 2, variant 2.1.9). Implemented in C++17.

## Task 1: Generic sorting

Both algorithms live in headers under `include/` and are fully generic: they sort raw arrays, `std::vector<T>` and any random-access range, for built-in types and user-defined types (via a comparator or a key extractor).

- `include/sorting.hpp` — **Library sort** (gapped insertion sort), `lab4::library_sort(first, last, comp)` plus a container overload.
- `include/spreadsort.hpp` — **Spreadsort** (hybrid distribution sort), `lab4::spreadsort(first, last)` for integers and `lab4::spreadsort(first, last, keyExtractor)` for user-defined types.

## Task 2: Graph container

`include/graph.hpp` defines `lab4::Graph<T>` — an undirected graph storing a value of type `T` at each vertex. The internal representation (an ordered, lexicographically sorted list of vertex-pair edges) is private.

Public API:

- type aliases: `value_type`, `size_type`, `vertex_id`, `edge_descriptor`, `vertex_iterator`/`const_vertex_iterator`, `edge_iterator`/`const_edge_iterator`;
- default and copy constructors, copy assignment, destructor;
- `empty()`, `clear()`, `swap()`;
- comparisons `==`, `!=`, `<`, `>`, `<=`, `>=`;
- lookups: `contains_vertex`, `has_edge`, `vertex_count`, `edge_count`, `degree(vertex)`, `edge_degree(edge)`, `vertex_value`;
- mutation: `add_vertex`, `add_edge`, `remove_vertex`, `remove_edge`;
- bidirectional iterators over all vertices, all edges, incident edges of a vertex and adjacent vertices of a vertex, each with reverse variants (`vertex_rbegin/rend`, `edge_rbegin/rend`);
- `remove_vertex(iterator)` and `remove_edge(iterator)`;
- `operator<<` printing the container via `std::for_each` over its iterators;
- `lab4::GraphError` thrown on every error condition (unknown vertex/edge, duplicate edge, self-loop, dereferencing an end or invalidated iterator).

Like `std::set` iterators, graph iterators expose read-only data, so each iterator type serves as its own const iterator.

## Build and test from the console

```bash
cd lab4
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build -C Release --output-on-failure

# coverage
cmake -B build-cov -S . -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS=--coverage
cmake --build build-cov -j
./build-cov/lab4_tests
lcov --capture --directory build-cov --output-file coverage.info
lcov --extract coverage.info '*/lab4/include/*' --output-file coverage.info
lcov --list coverage.info
```

## CLI demo

```bash
./build/lab4_cli
```

The menu demonstrates both generic sorting algorithms on `int`, `std::string` and a user-defined `Person` type, and every graph behavior: adding/removing vertices and edges, lookups, degrees, all iterators (forward, reverse, incident, adjacent), removal through iterators, printing and clearing.

## CI/CD

`.github/workflows/lab4.yml` builds the project, runs the GoogleTest suite, lints with clang-tidy, measures line coverage with lcov and fails below 90%, and publishes a runnable release artifact on `main`.
