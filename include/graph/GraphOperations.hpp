#pragma once
#include "graph/Graph.hpp"

class GraphOperations {
public:
    Graph transpose(const Graph& G) const;
    Graph complement(const Graph& G) const;
    std::vector<std::vector<int>> adjacencyMatrix(const Graph& G) const;
    bool hasCycle(const Graph& G) const;
};
