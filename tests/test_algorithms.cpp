#include "graph/Connectivity.hpp"
#include "graph/Euler.hpp"
#include "graph/ShortestPaths.hpp"
#include "graph/SpanningTree.hpp"
#include "graph/Traversal.hpp"

#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace std;

void checkEuler(const Graph& G) {
    int n = G.size(), m = G.edgeCount();
    Euler euler;
    auto ans = euler.hierholzer(G);
    vector<bool> used(m, false);
    function<bool(int, int)> walk = [&](int u, int k) {
        if (k == m) {
            return true;
        }
        for (auto [v, id] : G.neighbors(u)) {
            if (!used[id]) {
                used[id] = true;
                bool ok = walk(v, k + 1);
                used[id] = false;
                if (ok) {
                    return true;
                }
            }
        }
        return false;
    };
    bool exists = (m == 0);
    for (int u = 1; u <= n && !exists; u++) {
        exists = walk(u, 0);
    }
    assert(ans.exists == exists);
    if (!exists) {
        return;
    }
    assert(ans.edgeIds.size() == static_cast<size_t>(m));
    assert(ans.vertices.size() == static_cast<size_t>(n == 0 ? 0 : m + 1));
    fill(used.begin(), used.end(), false);
    for (int i = 0; i < m; i++) {
        int id = ans.edgeIds[i];
        assert(id >= 0 && id < m && !used[id]);
        used[id] = true;
        auto [u, v, w] = G.edge(id);
        int a = ans.vertices[i], b = ans.vertices[i + 1];
        assert((a == u && b == v) || (!G.isDirected() && a == v && b == u));
    }
}

void checkSCC(const Graph& G) {
    Connectivity connectivity;
    Traversal traversal;
    auto scc = connectivity.tarjan(G);
    int n = G.size();
    vector<int> comp(n + 1, -1);
    for (size_t i = 0; i < scc.size(); i++) {
        for (int u : scc[i]) {
            assert(comp[u] == -1);
            comp[u] = static_cast<int>(i);
        }
    }
    vector<vector<int>> d(n + 1);
    for (int u = 1; u <= n; u++) {
        assert(comp[u] != -1);
        d[u] = traversal.bfs(G, u).d;
    }
    for (int u = 1; u <= n; u++) {
        for (int v = 1; v <= n; v++) {
            assert((comp[u] == comp[v]) == (d[u][v] != -1 && d[v][u] != -1));
        }
    }
}

void checkBlocks(const Graph& G) {
    // Enumerate maximal vertex subsets whose induced graph stays connected
    // after deleting any one vertex (also admit isolated singleton blocks).
    int n = G.size();
    auto connected = [&](int mask) {
        if (mask == 0) {
            return true;
        }
        int s = 1;
        while (!(mask & (1 << (s - 1)))) {
            s++;
        }
        int visited = 1 << (s - 1);
        vector<int> st{s};
        while (!st.empty()) {
            int u = st.back();
            st.pop_back();
            for (auto [v, id] : G.neighbors(u)) {
                int bit = 1 << (v - 1);
                if ((mask & bit) && !(visited & bit)) {
                    visited |= bit;
                    st.push_back(v);
                }
            }
        }
        return visited == mask;
    };
    vector<int> candidates, expected;
    for (int mask = 1; mask < (1 << n); mask++) {
        bool ok = connected(mask);
        for (int u = 1; u <= n && ok; u++) {
            if (mask & (1 << (u - 1))) {
                ok = connected(mask ^ (1 << (u - 1)));
            }
        }
        if (ok) {
            candidates.push_back(mask);
        }
    }
    for (int mask : candidates) {
        bool maximal = true;
        for (int other : candidates) {
            if (other != mask && (mask & other) == mask) {
                maximal = false;
            }
        }
        if (maximal) {
            expected.push_back(mask);
        }
    }
    vector<int> found;
    for (const auto& comp : Connectivity().blocks(G)) {
        int mask = 0;
        for (int u : comp) {
            assert(!(mask & (1 << (u - 1))));
            mask |= 1 << (u - 1);
        }
        found.push_back(mask);
    }
    sort(found.begin(), found.end());
    assert(found == expected);
}

void checkPaths(const Graph& G, bool nonnegative, bool dag) {
    ShortestPaths paths;
    auto floyd = paths.floydWarshall(G);
    auto johnson = paths.johnson(G);
    auto square = paths.repeatedSquaring(G);
    auto closure = paths.transitiveClosure(G);
    assert(square.negativeCycle == floyd.negativeCycle);
    if (!floyd.negativeCycle) {
        assert(square.d == floyd.d);
    }
    for (int s = 1; s <= G.size(); s++) {
        auto d = Traversal().bfs(G, s).d;
        for (int v = 1; v <= G.size(); v++) {
            assert(closure[s][v] == (d[v] != -1));
        }
    }
    if (nonnegative) {
        auto bottleneck = paths.bottleneck(G);
        for (int s = 1; s <= G.size(); s++) {
            for (int t = 1; t <= G.size(); t++) {
                // For small positive integer weights, find smallest threshold
                // whose restricted graph permits reachability.
                long long optimum = ShortestPaths::INF;
                for (int limit = 0; limit <= 20; limit++) {
                    Graph H(G.size(), G.isDirected());
                    for (auto [u, v, w] : G.allEdges()) {
                        if (w <= limit) {
                            H.addEdge(u, v);
                        }
                    }
                    if (Traversal().bfs(H, s).d[t] != -1) {
                        optimum = limit;
                        break;
                    }
                }
                assert(bottleneck[s][t] == optimum);
            }
        }
    }
    assert(floyd.negativeCycle == johnson.negativeCycle);
    if (!floyd.negativeCycle) {
        assert(floyd.d == johnson.d);
    }
    bool reachableNegativeCycle = false;
    for (int s = 1; s <= G.size(); s++) {
        auto bellman = paths.bellmanFord(G, s);
        if (bellman.negativeCycle) {
            reachableNegativeCycle = true;
        }
        if (!floyd.negativeCycle) {
            assert(!bellman.negativeCycle);
            assert(bellman.d == floyd.d[s]);
        }
        if (nonnegative) {
            assert(paths.dijkstra(G, s).d == bellman.d);
        }
        if (dag) {
            assert(paths.dagShortestPaths(G, s).d == bellman.d);
        }
    }
    assert(reachableNegativeCycle == floyd.negativeCycle);
}

void checkForest(const Graph& G) {
    SpanningTree spanning;
    auto a = spanning.prim(G);
    auto b = spanning.kruskal(G);
    int n = G.size(), m = G.edgeCount();
    assert(a.components == b.components && a.weight == b.weight);
    int count = static_cast<int>(Traversal().connectedComponents(G).size());
    assert(b.components == count);
    bool found = false;
    long long best = 0;
    for (int mask = 0; mask < (1 << m); mask++) {
        DisjointSet dsu(n);
        int components = n;
        long long w = 0;
        bool valid = true;
        for (int id = 0; id < m; id++) {
            if (mask & (1 << id)) {
                const auto& e = G.edge(id);
                if (!dsu.unite(e.u, e.v)) {
                    valid = false;
                    break;
                }
                components--;
                w += e.w;
            }
        }
        if (valid && components == count && (!found || w < best)) {
            best = w;
            found = true;
        }
    }
    assert(found && best == a.weight);
    for (const auto& result : {a, b}) {
        DisjointSet dsu(n);
        long long w = 0;
        for (int id : result.edgeIds) {
            auto e = G.edge(id);
            assert(dsu.unite(e.u, e.v));
            w += e.w;
        }
        assert(w == best && result.edgeIds.size() == static_cast<size_t>(n - count));
    }
}

int main() {
    mt19937 rng(20261227);
    checkEuler(Graph(0));
    checkForest(Graph(0));
    for (int n = 1; n <= 5; n++) {
        vector<pair<int, int>> pairs;
        for (int u = 1; u <= n; u++) {
            for (int v = u + 1; v <= n; v++) {
                pairs.push_back({u, v});
            }
        }
        for (int mask = 0; mask < (1 << pairs.size()); mask++) {
            Graph G(n);
            for (size_t i = 0; i < pairs.size(); i++) {
                if (mask & (1 << i)) {
                    G.addEdge(pairs[i].first, pairs[i].second);
                }
            }
            checkBlocks(G);
        }
    }
    for (int t = 0; t < 350; t++) {
        int n = 1 + rng() % 6, m = rng() % 9;
        Graph U(n), D(n, true), A(n, true), P(n, true);
        vector<int> h(n + 1);
        for (int i = 1; i <= n; i++) {
            h[i] = static_cast<int>(rng() % 21) - 10;
        }
        for (int i = 0; i < m; i++) {
            int u = 1 + rng() % n, v = 1 + rng() % n;
            int w = static_cast<int>(rng() % 21) - 10;
            U.addEdge(u, v, w);
            D.addEdge(u, v, w);
            P.addEdge(u, v, static_cast<int>(rng() % 8) + h[v] - h[u]);
            if (u < v) {
                A.addEdge(u, v, w);
            }
            else if (v < u) {
                A.addEdge(v, u, w);
            }
        }
        checkEuler(U);
        checkEuler(D);
        checkBlocks(U);
        checkSCC(D);
        checkPaths(D, false, false);
        checkPaths(P, false, false);
        checkPaths(A, false, true);
        checkForest(U);

        Graph N(n, t % 2 == 0);
        for (const auto& e : U.allEdges()) {
            N.addEdge(e.u, e.v, e.w + 10);
        }
        checkPaths(N, true, false);
    }

    Graph G(4, true);
    G.addEdge(1, 2, 3);
    G.addEdge(3, 4, -1);
    G.addEdge(4, 3, -1);
    ShortestPaths paths;
    assert(!paths.bellmanFord(G, 1).negativeCycle);
    assert(paths.bellmanFord(G, 3).negativeCycle);
    assert(paths.johnson(G).negativeCycle);
    assert(paths.floydWarshall(G).negativeCycle);
    bool thrown = false;
    try {
        paths.topologicalOrder(G);
    }
    catch (const invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
    thrown = false;
    try {
        paths.dijkstra(G, 1);
    }
    catch (const invalid_argument&) {
        thrown = true;
    }
    assert(thrown);

    Graph big(3, true);
    big.addEdge(1, 2, ShortestPaths::INF - 1);
    big.addEdge(2, 3, 5);
    thrown = false;
    try {
        paths.dijkstra(big, 1);
    }
    catch (const overflow_error&) {
        thrown = true;
    }
    assert(thrown);
    cout << "Algorithm cross-checks passed (1099 block graphs, 350 random batches)\n";
}
