// Stands in for the part of Boost.Graph that PlaneGCS uses: an undirected graph of numbered vertices and its connected
// parts, to split a sketch into parts that are solved one by one (GCS.cpp, System::initSolution). A union-find
// instead of Boost's depth-first search; the parts are numbered the same way, in the order of their lowest vertex.
// HackCAD's own file, MIT.
#pragma once

#include <cstddef>
#include <algorithm>
#include <vector>

namespace boost
{
struct vecS
{};
struct undirectedS
{};

template<typename OutEdges, typename Vertices, typename Direction>
class adjacency_list
{
public:
    std::vector<int> parent;  // of each vertex, in the union-find

    int root(int vertex)
    {
        while (parent[vertex] != vertex) {
            parent[vertex] = parent[parent[vertex]];
            vertex = parent[vertex];
        }
        return vertex;
    }
};

template<typename O, typename V, typename D>
int add_vertex(adjacency_list<O, V, D>& graph)
{
    graph.parent.push_back(int(graph.parent.size()));
    return int(graph.parent.size()) - 1;
}

template<typename O, typename V, typename D>
void add_edge(int a, int b, adjacency_list<O, V, D>& graph)
{
    int ra = graph.root(a);
    int rb = graph.root(b);
    if (ra != rb) {
        graph.parent[std::max(ra, rb)] = std::min(ra, rb);
    }
}

template<typename O, typename V, typename D>
std::size_t num_vertices(const adjacency_list<O, V, D>& graph)
{
    return graph.parent.size();
}

// Writes the number of its part to component[vertex] and returns how many parts there are.
template<typename O, typename V, typename D>
int connected_components(adjacency_list<O, V, D>& graph, int* component)
{
    int count = 0;
    std::vector<int> number(graph.parent.size(), -1);
    for (int vertex = 0; vertex < int(graph.parent.size()); ++vertex) {
        int root = graph.root(vertex);
        if (number[root] < 0) {
            number[root] = count++;
        }
        component[vertex] = number[root];
    }
    return count;
}
}  // namespace boost
