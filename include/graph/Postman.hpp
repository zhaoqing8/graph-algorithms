#pragma once
#include "graph/Graph.hpp"
#include <utility>

struct PostmanResult {
    bool exists;
    long long cost;
    std::vector<int> vertices;
    std::vector<int> edgeIds;
    std::vector<std::pair<int, int>> pairs;
};

class Postman {
public:
    static constexpr int MAX_ODD_VERTICES = 20;
    PostmanResult chinesePostman(const Graph& G) const;
};
