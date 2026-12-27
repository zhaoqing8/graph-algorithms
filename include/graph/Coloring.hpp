#pragma once
#include "graph/Graph.hpp"

struct ColoringResult {
    int colors;
    std::vector<int> color;
};

class Coloring {
private:
    static std::vector<int> MDMatching(const Graph& G, const std::vector<int>& ids,
                                       const std::vector<int>& d, int delta,
                                       const std::vector<int>& part);
    static void EulerPartition(const Graph& G, const std::vector<int>& ids,
                               std::vector<int>& E1, std::vector<int>& E2);
    static void DCEC(const Graph& G, const std::vector<int>& ids,
                     const std::vector<int>& part, ColoringResult& ans);
public:
    ColoringResult greedyVertex(const Graph& G) const;
    ColoringResult bipartiteEdge(const Graph& G) const;
    ColoringResult mishraGries(const Graph& G) const;
};
