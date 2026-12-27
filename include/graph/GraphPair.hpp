#pragma once
#include <set>
#include <utility>
#include <vector>

// Two simple graphs on the same vertices, represented by toggled edge sets.
class GraphPair {
private:
    int n;
    long long M, C;
    std::set<std::pair<int, int>> S1, S2;
    bool flipped1, flipped2;
    static void checkGraphId(int graph_id);

public:
    explicit GraphPair(int n);
    void toggle_edges(int graph_id, const std::vector<std::pair<int, int>>& edges);
    void complement(int graph_id);
    std::pair<long long, long long> edge_counts() const;
    std::pair<long long, long long> intersection_union_edge_counts() const;
};
