#pragma once
#include "graph/Graph.hpp"

class Planarity {
private:
    static bool DMPBlock(const Graph& G);
public:
    bool dmp(const Graph& G) const;
};
