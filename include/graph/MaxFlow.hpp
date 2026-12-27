#pragma once
#include "graph/Graph.hpp"

class FlowNetwork {
private:
    Graph G;
public:
    explicit FlowNetwork(int n);
    int addArc(int u, int v, long long capacity);
    const Graph& graph() const;
};

struct FlowResult {
    long long value;
    std::vector<long long> flow;
    std::vector<bool> sourceSide;
};

class MaxFlow {
private:
    static FlowResult solve(const FlowNetwork& network, int s, int t, bool bfs);
public:
    FlowResult fordFulkerson(const FlowNetwork& network, int s, int t) const;
    FlowResult edmondsKarp(const FlowNetwork& network, int s, int t) const;
};
