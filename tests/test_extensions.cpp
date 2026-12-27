#include "graph/Connectivity.hpp"
#include "graph/GraphOperations.hpp"
#include "graph/GraphPair.hpp"
#include "graph/TravelingSalesman.hpp"
#include "graph/Traversal.hpp"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>

using namespace std;

void checkConnectivity(const Graph& G) {
    int n = G.size(), edge = G.edgeCount(), vertex = n > 0 ? n - 1 : 0;
    if (n <= 1) {
        edge = 0;
    }
    for (int mask = 1; mask < (1 << n) - 1; mask++) {
        int cut = 0;
        for (auto [u, v, w] : G.allEdges()) {
            if (bool(mask & (1 << (u - 1))) != bool(mask & (1 << (v - 1)))) {
                cut++;
            }
        }
        edge = min(edge, cut);
    }
    for (int mask = 0; mask < (1 << n); mask++) {
        int removed = 0, s = 0;
        for (int u = 1; u <= n; u++) {
            if (mask & (1 << (u - 1))) {
                removed++;
            }
            else {
                s = u;
            }
        }
        if (removed >= vertex || s == 0) {
            continue;
        }
        vector<int> st{s};
        vector<bool> seen(n + 1, false);
        seen[s] = true;
        int count = 0;
        while (!st.empty()) {
            int u = st.back();
            st.pop_back();
            count++;
            for (auto [v, id] : G.neighbors(u)) {
                if (!seen[v] && !(mask & (1 << (v - 1)))) {
                    seen[v] = true;
                    st.push_back(v);
                }
            }
        }
        if (count != n - removed) {
            vertex = removed;
        }
    }
    Connectivity connectivity;
    assert(connectivity.edgeConnectivity(G) == edge);
    assert(connectivity.vertexConnectivity(G) == vertex);
    auto ans = connectivity.strongOrientation(G);
    assert(ans.exists == (n <= 1 || edge >= 2));
    if (ans.exists) {
        Graph D(n, true);
        assert(ans.arcs.size() == static_cast<size_t>(G.edgeCount()));
        for (int id = 0; id < G.edgeCount(); id++) {
            auto [u, v, w] = G.edge(id);
            auto a = ans.arcs[id];
            assert((u == a.u && v == a.v) || (u == a.v && v == a.u));
            assert(a.w == w);
            D.addEdge(a.u, a.v, a.w);
        }
        assert(connectivity.tarjan(D).size() == static_cast<size_t>(n == 0 ? 0 : 1));
    }
}

void checkTSP(const Graph& G, const vector<vector<long long>>& d, int s) {
    int n = G.size();
    TravelingSalesman tsp;
    auto verify = [&](const TourResult& ans) {
        assert(ans.vertices.size() == static_cast<size_t>(n + 1));
        assert(ans.vertices.front() == s && ans.vertices.back() == s);
        vector<bool> used(n + 1, false);
        long long w = 0;
        for (int i = 0; i < n; i++) {
            int u = ans.vertices[i];
            assert(!used[u]);
            used[u] = true;
            w += d[u][ans.vertices[i + 1]];
        }
        assert(w == ans.cost);
    };
    auto a = tsp.nearestNeighbor(G, s), b = tsp.christofides(G, s);
    verify(a);
    verify(b);
    vector<int> V;
    for (int u = 1; u <= n; u++) {
        if (u != s) {
            V.push_back(u);
        }
    }
    long long optimum = numeric_limits<long long>::max();
    do {
        long long w = 0;
        int u = s;
        for (int v : V) {
            w += d[u][v];
            u = v;
        }
        w += d[u][s];
        optimum = min(optimum, w);
    } while (next_permutation(V.begin(), V.end()));
    assert(a.cost >= optimum && b.cost >= optimum);
    assert(2 * b.cost <= 3 * optimum);
}

void checkGraphPair(mt19937& rng) {
    int n = 8;
    GraphPair pair(n);
    vector<vector<vector<bool>>> G(2, vector<vector<bool>>(n + 1, vector<bool>(n + 1, false)));
    for (int step = 0; step < 500; step++) {
        int g = rng() % 2;
        if (rng() % 4 == 0) {
            pair.complement(g + 1);
            for (int u = 1; u <= n; u++) {
                for (int v = u + 1; v <= n; v++) {
                    G[g][u][v] = !G[g][u][v];
                }
            }
        }
        else {
            int u = 1 + rng() % n, v = 1 + rng() % n;
            if (u == v) {
                continue;
            }
            pair.toggle_edges(g + 1, {{u, v}});
            if (u > v) {
                swap(u, v);
            }
            G[g][u][v] = !G[g][u][v];
        }
        long long a = 0, b = 0, p = 0, q = 0;
        for (int u = 1; u <= n; u++) {
            for (int v = u + 1; v <= n; v++) {
                a += G[0][u][v];
                b += G[1][u][v];
                p += G[0][u][v] && G[1][u][v];
                q += G[0][u][v] || G[1][u][v];
            }
        }
        assert((pair.edge_counts() == make_pair(a, b)));
        assert((pair.intersection_union_edge_counts() == make_pair(p, q)));
    }
}

int main() {
    Connectivity connectivity;
    GraphOperations operations;
    checkConnectivity(Graph(0));
    for (int n = 1; n <= 5; n++) {
        vector<pair<int, int>> E;
        for (int u = 1; u <= n; u++) {
            for (int v = u + 1; v <= n; v++) {
                E.push_back({u, v});
            }
        }
        for (int mask = 0; mask < (1 << E.size()); mask++) {
            Graph G(n);
            for (size_t i = 0; i < E.size(); i++) {
                if (mask & (1 << i)) {
                    G.addEdge(E[i].first, E[i].second);
                }
            }
            checkConnectivity(G);
            assert(operations.adjacencyMatrix(operations.complement(operations.complement(G))) ==
                   operations.adjacencyMatrix(G));
            auto components = Traversal().connectedComponents(G).size();
            assert(operations.hasCycle(G) ==
                   (G.edgeCount() > n - static_cast<int>(components)));
        }
    }
    mt19937 rng(20261230);
    checkGraphPair(rng);
    for (int t = 0; t < 160; t++) {
        int n = 1 + rng() % 8;
        Graph G(n), M(n);
        vector<pair<int, int>> pos(n + 1);
        vector<vector<long long>> d(n + 1, vector<long long>(n + 1, 0));
        for (int i = 1; i <= n; i++) {
            pos[i] = {rng() % 20, rng() % 20};
        }
        for (int i = 0; i < 12; i++) {
            G.addEdge(1 + rng() % n, 1 + rng() % n);
        }
        checkConnectivity(G);
        for (int u = 1; u <= n; u++) {
            for (int v = u + 1; v <= n; v++) {
                d[u][v] = d[v][u] = abs(pos[u].first - pos[v].first) + abs(pos[u].second - pos[v].second);
                M.addEdge(u, v, d[u][v]);
            }
        }
        checkTSP(M, d, 1 + rng() % n);
    }
    Graph D(3, true);
    D.addEdge(1, 2);
    D.addEdge(2, 3);
    assert(!operations.hasCycle(D));
    assert(operations.transpose(D).neighbors(3).front().v == 2);
    assert(connectivity.weaklyConnectedComponents(D).size() == 1);
    D.addEdge(3, 1);
    assert(operations.hasCycle(D));
    Graph invalid(3);
    invalid.addEdge(1, 2, 1);
    invalid.addEdge(2, 3, 1);
    invalid.addEdge(1, 3, 3);
    bool thrown = false;
    try {
        TravelingSalesman().christofides(invalid);
    }
    catch (const invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
    cout << "Extension tests passed (1099 simple graphs, 160 random batches, 500 GraphPair operations)\n";
}
