#pragma once
#include "graph/Graph.hpp"

struct TourResult {
    long long cost;
    std::vector<int> vertices;
};

class TravelingSalesman {
private:
    static std::vector<std::vector<long long>> metric(const Graph& G);
public:
    TourResult nearestNeighbor(const Graph& G, int s = 1) const;
    TourResult christofides(const Graph& G, int s = 1) const;
};
