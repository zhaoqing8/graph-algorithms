#pragma once
#include "graph/Graph.hpp"

struct EulerResult {
    bool exists;
    std::vector<int> vertices;
    std::vector<int> edgeIds;
};

class Euler {
public:
    EulerResult fleury(const Graph& G) const;
    EulerResult hierholzer(const Graph& G) const;
};
