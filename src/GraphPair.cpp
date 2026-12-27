#include "graph/GraphPair.hpp"
#include <algorithm>
#include <stdexcept>

using namespace std;

// Adapted directly from 1.2.cpp, preserving lazy complement flags and C.
GraphPair::GraphPair(int n) {
    if (n < 0) {
        throw invalid_argument("negative vertex count");
    }
    this->n = n;
    M = 1LL * n * (n - 1) / 2;
    flipped1 = false;
    flipped2 = false;
    C = 0;
}

void GraphPair::checkGraphId(int graph_id) {
    if (graph_id != 1 && graph_id != 2) {
        throw invalid_argument("graph_id must be 1 or 2");
    }
}

void GraphPair::toggle_edges(int graph_id, const vector<pair<int, int>>& edges) {
    checkGraphId(graph_id);
    for (auto [u, v] : edges) {
        if (u < 1 || u > n || v < 1 || v > n || u == v) {
            throw invalid_argument("invalid simple graph edge");
        }
    }
    auto& S = graph_id == 1 ? S1 : S2;
    const auto& T = graph_id == 1 ? S2 : S1;
    for (auto [u, v] : edges) {
        pair<int, int> e = minmax(u, v);
        if (S.count(e)) {
            S.erase(e);
            if (T.count(e)) {
                C--;
            }
        }
        else {
            S.insert(e);
            if (T.count(e)) {
                C++;
            }
        }
    }
}

void GraphPair::complement(int graph_id) {
    checkGraphId(graph_id);
    if (graph_id == 1) {
        flipped1 = !flipped1;
    }
    else {
        flipped2 = !flipped2;
    }
}

pair<long long, long long> GraphPair::edge_counts() const {
    long long a = static_cast<long long>(S1.size());
    long long b = static_cast<long long>(S2.size());
    if (flipped1) {
        a = M - a;
    }
    if (flipped2) {
        b = M - b;
    }
    return {a, b};
}

pair<long long, long long> GraphPair::intersection_union_edge_counts() const {
    auto [E1, E2] = edge_counts();
    long long p;
    if (!flipped1 && !flipped2) {
        p = C;
    }
    else if (flipped1 && !flipped2) {
        p = E2 - C;
    }
    else if (!flipped1 && flipped2) {
        p = E1 - C;
    }
    else {
        p = M - static_cast<long long>(S1.size()) - static_cast<long long>(S2.size()) + C;
    }
    long long q = E1 + E2 - p;
    return {p, q};
}
