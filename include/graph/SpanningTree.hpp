#pragma once
#include "graph/Graph.hpp"

class DisjointSet {
private:
    std::vector<int> fa, rank;
public:
    explicit DisjointSet(int n);
    int find(int u);
    bool unite(int u, int v);
};

struct TreeResult {
    long long weight;
    int components;
    std::vector<int> edgeIds;
};

class SpanningTree {
public:
    TreeResult prim(const Graph& G) const;
    TreeResult kruskal(const Graph& G) const;
};
