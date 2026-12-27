#include "graph/Matching.hpp"
#include "graph/MaxFlow.hpp"
#include "graph/Traversal.hpp"

#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>

using namespace std;

void checkMatching(const Graph& G) {
    int n = G.size();
    Matching matching;
    vector<vector<bool>> adj(n + 1, vector<bool>(n + 1, false));
    bool loopless = true;
    for (const auto& e : G.allEdges()) {
        if (e.u != e.v) {
            adj[e.u][e.v] = adj[e.v][e.u] = true;
        }
        else {
            loopless = false;
        }
    }
    vector<int> memo(1 << n, -1);
    function<int(int)> best = [&](int mask) {
        if (mask == 0) {
            return 0;
        }
        if (memo[mask] != -1) {
            return memo[mask];
        }
        int u = 1;
        while (!(mask & (1 << (u - 1)))) {
            u++;
        }
        int rest = mask ^ (1 << (u - 1));
        int ans = best(rest);
        for (int v = u + 1; v <= n; v++) {
            if ((rest & (1 << (v - 1))) && adj[u][v]) {
                ans = max(ans, 1 + best(rest ^ (1 << (v - 1))));
            }
        }
        return memo[mask] = ans;
    };
    int optimum = best((1 << n) - 1);
    auto verify = [&](const MatchingResult& ans) {
        assert(ans.count == optimum && ans.edgeIds.size() == static_cast<size_t>(optimum));
        assert(ans.match.size() == static_cast<size_t>(n + 1));
        vector<bool> used(n + 1, false);
        for (int id : ans.edgeIds) {
            auto [u, v, w] = G.edge(id);
            assert(u != v && !used[u] && !used[v]);
            assert(ans.match[u] == v && ans.match[v] == u);
            used[u] = used[v] = true;
        }
        for (int u = 1; u <= n; u++) {
            assert((ans.match[u] != 0) == used[u]);
        }
    };
    verify(matching.blossom(G));
    if (Traversal().isBipartite(G).bipartite) {
        verify(matching.hungarian(G));
        verify(matching.hopcroftKarp(G));
    }
    if (loopless) {
        auto cover = matching.minimumEdgeCover(G);
        bool possible = true;
        for (int u = 1; u <= n; u++) {
            if (G.neighbors(u).empty()) {
                possible = false;
            }
        }
        assert(cover.exists == possible);
        if (possible) {
            assert(cover.edgeIds.size() == static_cast<size_t>(n - optimum));
            vector<bool> covered(n + 1, false);
            for (int id : cover.edgeIds) {
                auto e = G.edge(id);
                covered[e.u] = covered[e.v] = true;
            }
            for (int u = 1; u <= n; u++) {
                assert(covered[u]);
            }
        }
    }
}

void checkFlow(const FlowNetwork& N, int s, int t) {
    const Graph& G = N.graph();
    int n = G.size();
    long long optimum = numeric_limits<long long>::max();
    for (int mask = 0; mask < (1 << n); mask++) {
        if (!(mask & (1 << (s - 1))) || (mask & (1 << (t - 1)))) {
            continue;
        }
        long long c = 0;
        for (auto [u, v, w] : G.allEdges()) {
            if ((mask & (1 << (u - 1))) && !(mask & (1 << (v - 1)))) {
                c += w;
            }
        }
        optimum = min(optimum, c);
    }
    MaxFlow flow;
    auto verify = [&](const FlowResult& ans) {
        assert(ans.value == optimum && ans.sourceSide[s] && !ans.sourceSide[t]);
        long long cut = 0;
        vector<long long> balance(n + 1, 0);
        for (int id = 0; id < G.edgeCount(); id++) {
            auto [u, v, w] = G.edge(id);
            long long f = ans.flow[id];
            assert(f >= 0 && f <= w);
            balance[u] -= f;
            balance[v] += f;
            if (ans.sourceSide[u] && !ans.sourceSide[v]) {
                cut += w;
            }
        }
        assert(cut == ans.value);
        for (int u = 1; u <= n; u++) {
            long long expected = u == s ? -optimum : (u == t ? optimum : 0);
            assert(balance[u] == expected);
        }
    };
    verify(flow.fordFulkerson(N, s, t));
    verify(flow.edmondsKarp(N, s, t));
}

int main() {
    checkMatching(Graph(0));
    int graphs = 0;
    for (int n = 1; n <= 6; n++) {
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
            checkMatching(G);
            graphs++;
        }
    }
    mt19937 rng(20261228);
    for (int trial = 0; trial < 400; trial++) {
        int n = 2 + rng() % 9;
        Graph G(n), B(n);
        FlowNetwork N(n);
        for (int i = 0; i < 28; i++) {
            int u = 1 + rng() % n, v = 1 + rng() % n;
            G.addEdge(u, v);
            if ((u % 2) != (v % 2)) {
                B.addEdge(u, v);
            }
            N.addArc(u, v, rng() % 10);
        }
        checkMatching(G);
        checkMatching(B);
        checkFlow(N, 1, n);
    }
    FlowNetwork N(2);
    N.addArc(1, 2, 9'000'000'000LL);
    N.addArc(2, 1, 7);
    N.addArc(1, 2, 8);
    checkFlow(N, 1, 2);
    bool thrown = false;
    try {
        MaxFlow().fordFulkerson(N, 1, 1);
    }
    catch (const invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
    FlowNetwork big(2);
    big.addArc(1, 2, numeric_limits<long long>::max());
    big.addArc(1, 2, 1);
    thrown = false;
    try {
        MaxFlow().edmondsKarp(big, 1, 2);
    }
    catch (const overflow_error&) {
        thrown = true;
    }
    assert(thrown);
    cout << "Matching/flow passed (" << graphs << " exhaustive graphs, 400 random batches)\n";
}
