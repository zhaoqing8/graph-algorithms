#pragma once
#include "graph/Graph.hpp"
#include <limits>

struct PathResult {
    bool negativeCycle = false;
    std::vector<long long> d;
    std::vector<int> parent;
};

struct AllPairsResult {
    bool negativeCycle = false;
    std::vector<std::vector<long long>> d;
};

class ShortestPaths {
private:
    static PathResult dijkstra(const Graph& G, int s,
                               const std::vector<long long>& h);
public:
    static constexpr long long INF = std::numeric_limits<long long>::max();
    PathResult dijkstra(const Graph& G, int s) const;
    PathResult bellmanFord(const Graph& G, int s) const;
    std::vector<int> topologicalOrder(const Graph& G) const;
    PathResult dagShortestPaths(const Graph& G, int s) const;
    AllPairsResult floydWarshall(const Graph& G) const;
    AllPairsResult johnson(const Graph& G) const;
    AllPairsResult repeatedSquaring(const Graph& G) const;
    std::vector<std::vector<long long>> bottleneck(const Graph& G) const;
    std::vector<std::vector<bool>> transitiveClosure(const Graph& G) const;
};
