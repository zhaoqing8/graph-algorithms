#pragma once
#include "graph/Graph.hpp"
#include <utility>

struct WeightedMatchingResult {
    long long weight;
    std::vector<std::pair<int, int>> pairs;
    std::vector<int> edgeIds;
};

class WeightedMatching {
public:
    static constexpr int MAX_VERTICES = 20;
    WeightedMatchingResult minimumWeightPerfectMatchingDP(const Graph& G) const;
};
