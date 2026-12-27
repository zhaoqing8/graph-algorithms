#pragma once

#include <vector>

struct Edge {
    int u;
    int v;
    long long w;
};

struct AdjEdge {
    int v;
    int id;
};

class Graph {
private:
    int n;
    bool directed;
    std::vector<Edge> edges;
    std::vector<std::vector<AdjEdge>> adj;

public:
    explicit Graph(int n, bool directed = false);
    int addEdge(int u, int v, long long w = 1);
    int size() const;
    int edgeCount() const;
    bool isDirected() const;
    const std::vector<AdjEdge>& neighbors(int u) const;
    const Edge& edge(int id) const;
    const std::vector<Edge>& allEdges() const;
    void checkVertex(int u) const;
};
