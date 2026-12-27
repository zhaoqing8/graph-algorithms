#pragma once
#include "graph/Graph.hpp"

class IndependentCoverDominating {
private:
    static std::vector<int> degreeGreedy(const Graph& G, bool minimum);
public:
    std::vector<int> maximalEdgeIndependentSet(const Graph& G) const;
    std::vector<int> approximateEdgeDominatingSet(const Graph& G) const;
    std::vector<int> approximateVertexIndependentSet(const Graph& G) const;
    std::vector<int> approximateVertexCover(const Graph& G) const;
    std::vector<int> approximateVertexDominatingSet(const Graph& G) const;
    std::vector<int> setCoverDominatingSet(const Graph& G) const;
};
