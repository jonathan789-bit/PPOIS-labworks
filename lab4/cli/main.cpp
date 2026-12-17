#include <algorithm>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "graph.hpp"
#include "sorting.hpp"
#include "spreadsort.hpp"

namespace {

using lab4::Graph;

// A user-defined type used to demonstrate generic sorting from the menu.
struct Person {
    std::string name;
    int age = 0;
};

std::ostream& operator<<(std::ostream& out, const Person& person) {
    return out << person.name << " (" << person.age << ")";
}

void printSeparator() {
    std::cout << "----------------------------------------\n";
}

template <typename Container>
void printVector(const std::string& title, const Container& data) {
    std::cout << title << ": ";
    for (const auto& item : data) {
        std::cout << item << " ";
    }
    std::cout << "\n";
}

void runSortingDemo() {
    printSeparator();
    std::cout << "Sorting demo\n";
    std::vector<int> numbers = {5, -3, 12, 0, 7, -3, 12, 1, 9, 4};
    printVector("Input (int vector)", numbers);

    std::vector<int> byLibrary = numbers;
    lab4::library_sort(byLibrary);
    printVector("Library sort", byLibrary);

    std::vector<int> bySpreadsort = numbers;
    lab4::spreadsort(bySpreadsort);
    printVector("Spreadsort", bySpreadsort);

    std::vector<std::string> words = {"pear", "apple", "fig", "banana"};
    printVector("Input (string vector)", words);
    lab4::library_sort(words);
    printVector("Library sort", words);

    std::vector<Person> people = {{"Alice", 30}, {"Bob", 25}, {"Carol", 35}};
    std::cout << "Input (user-defined Person vector): "
              << "Alice(30) Bob(25) Carol(35)\n";
    lab4::spreadsort(people, [](const Person& person) {
        return static_cast<unsigned long long>(person.age);
    });
    std::cout << "Spreadsort by age key: ";
    for (const auto& person : people) {
        std::cout << person << " ";
    }
    std::cout << "\n";
    lab4::library_sort(people, [](const Person& a, const Person& b) {
        return a.name < b.name;
    });
    std::cout << "Library sort by name:  ";
    for (const auto& person : people) {
        std::cout << person << " ";
    }
    std::cout << "\n";
}

int readInt(const std::string& prompt) {
    std::cout << prompt;
    long long value = 0;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter a number. " << prompt;
    }
    return static_cast<int>(value);
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::string line;
    std::getline(std::cin, line);
    return line;
}

void printGraph(const Graph<std::string>& graph) {
    std::cout << graph << "\n";
    std::cout << "vertices = " << graph.vertex_count()
              << ", edges = " << graph.edge_count() << "\n";
}

void runGraphMenu(Graph<std::string>& graph) {
    while (true) {
        printSeparator();
        std::cout << "Graph menu\n"
                  << " 1 - print graph\n"
                  << " 2 - add vertex\n"
                  << " 3 - add edge\n"
                  << " 4 - remove vertex\n"
                  << " 5 - remove edge\n"
                  << " 6 - contains vertex / has edge\n"
                  << " 7 - counts and degrees\n"
                  << " 8 - traverse vertices (forward and reverse)\n"
                  << " 9 - traverse edges (forward and reverse)\n"
                  << "10 - incident edges / adjacent vertices\n"
                  << "11 - remove via iterator\n"
                  << "12 - clear graph\n"
                  << " 0 - back\n";
        const int choice = readInt("Choice: ");
        try {
            if (choice == 0) {
                return;
            } else if (choice == 1) {
                printGraph(graph);
            } else if (choice == 2) {
                const std::string name = readLine("Vertex value: ");
                std::cout << "Created vertex "
                          << graph.add_vertex(name) << "\n";
            } else if (choice == 3) {
                const int a = readInt("First vertex id: ");
                const int b = readInt("Second vertex id: ");
                graph.add_edge(static_cast<std::size_t>(a),
                               static_cast<std::size_t>(b));
                std::cout << "Edge added\n";
            } else if (choice == 4) {
                graph.remove_vertex(
                    static_cast<std::size_t>(readInt("Vertex id: ")));
                std::cout << "Vertex removed\n";
            } else if (choice == 5) {
                const int a = readInt("First vertex id: ");
                const int b = readInt("Second vertex id: ");
                graph.remove_edge(static_cast<std::size_t>(a),
                                  static_cast<std::size_t>(b));
                std::cout << "Edge removed\n";
            } else if (choice == 6) {
                const std::size_t id =
                    static_cast<std::size_t>(readInt("Vertex id: "));
                std::cout << "contains_vertex: "
                          << (graph.contains_vertex(id) ? "yes" : "no")
                          << "\n";
                const std::size_t other =
                    static_cast<std::size_t>(readInt("Second vertex id: "));
                std::cout << "has_edge: "
                          << (graph.has_edge(id, other) ? "yes" : "no")
                          << "\n";
            } else if (choice == 7) {
                const std::size_t id =
                    static_cast<std::size_t>(readInt("Vertex id: "));
                std::cout << "vertices = " << graph.vertex_count()
                          << ", edges = " << graph.edge_count()
                          << ", degree(" << id << ") = "
                          << graph.degree(id) << "\n";
                const std::size_t other =
                    static_cast<std::size_t>(readInt("Edge second id: "));
                std::cout << "edge_degree = "
                          << graph.edge_degree(id, other) << "\n";
            } else if (choice == 8) {
                std::cout << "Forward:  ";
                for (auto it = graph.vertex_begin();
                     it != graph.vertex_end(); ++it) {
                    std::cout << "(" << (*it).first << ":" << (*it).second
                              << ") ";
                }
                std::cout << "\nReverse:  ";
                for (auto it = graph.vertex_rbegin();
                     it != graph.vertex_rend(); ++it) {
                    std::cout << "(" << (*it).first << ":" << (*it).second
                              << ") ";
                }
                std::cout << "\n";
            } else if (choice == 9) {
                std::cout << "Forward:  ";
                for (auto it = graph.edge_begin(); it != graph.edge_end();
                     ++it) {
                    std::cout << (*it).first << "-" << (*it).second << " ";
                }
                std::cout << "\nReverse:  ";
                for (auto it = graph.edge_rbegin(); it != graph.edge_rend();
                     ++it) {
                    std::cout << (*it).first << "-" << (*it).second << " ";
                }
                std::cout << "\n";
            } else if (choice == 10) {
                const std::size_t id =
                    static_cast<std::size_t>(readInt("Vertex id: "));
                auto edges = graph.incident_edges(id);
                std::cout << "Incident edges: ";
                for (auto it = edges.first; it != edges.second; ++it) {
                    std::cout << (*it).first << "-" << (*it).second << " ";
                }
                auto neighbors = graph.adjacent_vertices(id);
                std::cout << "\nAdjacent vertices: ";
                for (auto it = neighbors.first; it != neighbors.second;
                     ++it) {
                    std::cout << *it << " ";
                }
                std::cout << "\n";
            } else if (choice == 11) {
                const int kind = readInt(
                    "1 - remove vertex via iterator, "
                    "2 - remove edge via iterator: ");
                if (kind == 1) {
                    auto it = graph.vertex_begin();
                    const int steps = readInt("Steps forward: ");
                    for (int i = 0; i < steps && it != graph.vertex_end();
                         ++i) {
                        ++it;
                    }
                    graph.remove_vertex(it);
                    std::cout << "Vertex removed via iterator\n";
                } else if (kind == 2) {
                    auto it = graph.edge_begin();
                    const int steps = readInt("Steps forward: ");
                    for (int i = 0; i < steps && it != graph.edge_end();
                         ++i) {
                        ++it;
                    }
                    graph.remove_edge(it);
                    std::cout << "Edge removed via iterator\n";
                }
            } else if (choice == 12) {
                graph.clear();
                std::cout << "Graph cleared\n";
            } else {
                std::cout << "Unknown option\n";
            }
        } catch (const std::exception& error) {
            std::cout << "Error: " << error.what() << "\n";
        }
    }
}

void runMainMenu() {
    Graph<std::string> graph;
    graph.add_vertex("a");
    graph.add_vertex("b");
    graph.add_vertex("c");
    graph.add_edge(0, 1);
    graph.add_edge(1, 2);

    while (true) {
        printSeparator();
        std::cout << "Lab 4: generic sorting and graph container\n"
                  << "1 - sorting demo (library sort, spreadsort)\n"
                  << "2 - graph container demo\n"
                  << "0 - exit\n";
        const int choice = readInt("Choice: ");
        if (choice == 0) {
            std::cout << "Bye!\n";
            return;
        }
        if (choice == 1) {
            runSortingDemo();
        } else if (choice == 2) {
            runGraphMenu(graph);
        } else {
            std::cout << "Unknown option\n";
        }
    }
}

}  // namespace

int main() {
    runMainMenu();
    return 0;
}
