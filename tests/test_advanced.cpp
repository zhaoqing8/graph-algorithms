#include "graph/Coloring.hpp"
#include "graph/Euler.hpp"
#include "graph/IndependentCoverDominating.hpp"
#include "graph/Planarity.hpp"
#include "graph/Postman.hpp"
#include "graph/Traversal.hpp"
#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <set>
#include <tuple>
#include <stdexcept>

using namespace std;

void verifyEdgeColor(const Graph& G, const ColoringResult& ans, int bound) {
    assert(ans.colors <= bound);
    assert(ans.color.size() == static_cast<size_t>(G.edgeCount()));
    for (int u = 1; u <= G.size(); u++) {
        set<int> seen;
        for (auto [v, id] : G.neighbors(u)) {
            int c = ans.color[id];
            assert(c >= 1 && c <= ans.colors);
            assert(seen.insert(c).second);
        }
    }
}

void checkColoring(const Graph& G, bool simple) {
    int delta = 0;
    for (int u = 1; u <= G.size(); u++) {
        delta = max(delta, static_cast<int>(G.neighbors(u).size()));
    }
    Coloring coloring;
    auto ans = coloring.greedyVertex(G);
    assert(ans.colors <= delta + 1);
    for (int u = 1; u <= G.size(); u++) {
        assert(ans.color[u] >= 1 && ans.color[u] <= ans.colors);
    }
    for (auto [u, v, w] : G.allEdges()) {
        assert(ans.color[u] != ans.color[v]);
    }
    if (simple) {
        verifyEdgeColor(G, coloring.mishraGries(G), delta + 1);
    }
    if (Traversal().isBipartite(G).bipartite) {
        auto bip = coloring.bipartiteEdge(G);
        verifyEdgeColor(G, bip, delta);
        assert(bip.colors == delta);
    }
}

// Independent planarity oracle for small graphs via the excluded-minor
// characterization: detect K5 or K3,3 subgraphs, recursively contract edges
// to detect the two forbidden minors. Extra edges are harmless.
using Matrix = vector<vector<bool>>;

bool forbiddenSubgraph(const Matrix& A) {
    int n = static_cast<int>(A.size());
    for (int mask = 0; mask < (1 << n); mask++) {
        vector<int> V;
        for (int u = 0; u < n; u++) {
            if (mask & (1 << u)) {
                V.push_back(u);
            }
        }
        if (V.size() == 5) {
            bool complete = true;
            for (size_t i = 0; i < V.size(); i++) {
                for (size_t j = i + 1; j < V.size(); j++) {
                    if (!A[V[i]][V[j]]) {
                        complete = false;
                    }
                }
            }
            if (complete) {
                return true;
            }
        }
        else if (V.size() == 6) {
            for (int part = 1; part < 64; part += 2) {
                int cnt = 0;
                for (int i = 0; i < 6; i++) {
                    if (part & (1 << i)) {
                        cnt++;
                    }
                }
                if (cnt != 3) {
                    continue;
                }
                bool complete = true;
                for (int i = 0; i < 6; i++) {
                    for (int j = 0; j < 6; j++) {
                        if ((part & (1 << i)) && !(part & (1 << j)) &&
                            !A[V[i]][V[j]]) {
                            complete = false;
                        }
                    }
                }
                if (complete) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool forbiddenMinor(const Matrix& A) {
    int n = static_cast<int>(A.size());
    if (n < 5) {
        return false;
    }
    if (forbiddenSubgraph(A)) {
        return true;
    }
    if (n == 5) {
        return false;
    }
    for (int u = 0; u < n; u++) {
        for (int v = u + 1; v < n; v++) {
            if (!A[u][v]) {
                continue;
            }
            Matrix B(n - 1, vector<bool>(n - 1, false));
            auto index = [&](int x) {
                if (x == v) {
                    return u;
                }
                return x > v ? x - 1 : x;
            };
            for (int i = 0; i < n; i++) {
                for (int j = i + 1; j < n; j++) {
                    int a = index(i), b = index(j);
                    if (a != b && A[i][j]) {
                        B[a][b] = B[b][a] = true;
                    }
                }
            }
            if (forbiddenMinor(B)) {
                return true;
            }
        }
    }
    return false;
}

void checkPlanarity(const Graph& G) {
    int n = G.size();
    Matrix A(n, vector<bool>(n, false));
    for (auto [u, v, w] : G.allEdges()) {
        if (u != v) {
            A[u - 1][v - 1] = A[v - 1][u - 1] = true;
        }
    }
    assert(Planarity().dmp(G) == !forbiddenMinor(A));
}

void checkApproximation(const Graph& G) {
    IndependentCoverDominating solver;
    int n = G.size(), m = G.edgeCount(), delta = 0;
    auto I = solver.approximateVertexIndependentSet(G);
    auto C = solver.approximateVertexCover(G);
    auto D = solver.approximateVertexDominatingSet(G);
    auto greed = solver.setCoverDominatingSet(G);
    auto M = solver.maximalEdgeIndependentSet(G);
    assert(M == solver.approximateEdgeDominatingSet(G));
    auto mark = [&](const vector<int>& V) {
        vector<bool> selected(n + 1, false);
        for (int u : V) {
            assert(u >= 1 && u <= n && !selected[u]);
            selected[u] = true;
        }
        return selected;
    };
    auto independent = mark(I), cover = mark(C);
    auto dominating = mark(D), coverGreed = mark(greed);
    for (auto [u, v, w] : G.allEdges()) {
        assert(!independent[u] || !independent[v]);
        assert(cover[u] || cover[v]);
        assert(!dominating[u] || !dominating[v]); // CH 8.5 returns an independent dominating set
    }
    auto dominated = [&](const vector<bool>& A, int u) {
        if (A[u]) {
            return true;
        }
        for (auto [v, id] : G.neighbors(u)) {
            if (A[v]) {
                return true;
            }
        }
        return false;
    };
    for (int u = 1; u <= n; u++) {
        assert(dominated(dominating, u) && dominated(coverGreed, u));
        delta = max(delta, static_cast<int>(G.neighbors(u).size()));
    }
    vector<bool> matched(n + 1, false);
    for (int id : M) {
        auto e = G.edge(id);
        assert(!matched[e.u] && !matched[e.v]);
        matched[e.u] = matched[e.v] = true;
    }
    for (auto [u, v, w] : G.allEdges()) {
        assert(matched[u] || matched[v]);
    }
    // Exact independent-set and cover sizes by enumeration.
    int alpha = 0;
    for (int mask = 0; mask < (1 << n); mask++) {
        bool ok = true;
        int count = 0;
        for (int u = 1; u <= n; u++) {
            if (mask & (1 << (u - 1))) {
                count++;
            }
        }
        for (auto [u, v, w] : G.allEdges()) {
            if ((mask & (1 << (u - 1))) && (mask & (1 << (v - 1)))) {
                ok = false;
                break;
            }
        }
        if (ok) {
            alpha = max(alpha, count);
        }
    }
    assert(static_cast<int>(I.size()) * (delta + 1) >= alpha);
    assert(C.size() <= static_cast<size_t>(2 * (n - alpha)));
    if (m <= 10) {
        int gamma = m;
        for (int mask = 0; mask < (1 << m); mask++) {
            vector<bool> touched(n + 1, false);
            int count = 0;
            for (int id = 0; id < m; id++) {
                if (mask & (1 << id)) {
                    auto [u, v, w] = G.edge(id);
                    touched[u] = touched[v] = true;
                    count++;
                }
            }
            bool ok = true;
            for (auto [u, v, w] : G.allEdges()) {
                if (!touched[u] && !touched[v]) {
                    ok = false;
                }
            }
            if (ok) {
                gamma = min(gamma, count);
            }
        }
        assert(M.size() <= static_cast<size_t>(2 * gamma));
    }
}

void verifyRoute(const Graph& G, const vector<int>& V, const vector<int>& E, bool once) {
    assert(V.size() == E.size() + 1);
    vector<int> used(G.edgeCount(), 0);
    for (size_t i = 0; i < E.size(); i++) {
        int id = E[i];
        assert(id >= 0 && id < G.edgeCount());
        auto [u, v, w] = G.edge(id);
        assert((V[i] == u && V[i + 1] == v) || (V[i] == v && V[i + 1] == u));
        used[id]++;
    }
    for (int x : used) {
        assert(x >= 1 && (!once || x == 1));
    }
}

void checkPostman(const Graph& G) {
    auto ans = Postman().chinesePostman(G);
    int n = G.size(), m = G.edgeCount();
    if (m == 0) {
        assert(ans.exists && ans.cost == 0 && ans.edgeIds.empty());
        return;
    }
    int s = 1;
    while (G.neighbors(s).empty()) {
        s++;
    }
    // Exact oracle: shortest closed walk on states (visited-edge mask, vertex).
    int full = (1 << m) - 1;
    long long INF = numeric_limits<long long>::max();
    vector<vector<long long>> d(full + 1, vector<long long>(n + 1, INF));
    priority_queue<tuple<long long, int, int>,
                   vector<tuple<long long, int, int>>, greater<tuple<long long, int, int>>> Q;
    d[0][s] = 0;
    Q.push({0, 0, s});
    while (!Q.empty()) {
        auto [w, mask, u] = Q.top();
        Q.pop();
        if (w != d[mask][u]) {
            continue;
        }
        for (auto [v, id] : G.neighbors(u)) {
            int next = mask | (1 << id);
            long long val = w + G.edge(id).w;
            if (val < d[next][v]) {
                d[next][v] = val;
                Q.push({val, next, v});
            }
        }
    }
    assert(ans.exists == (d[full][s] != INF));
    if (ans.exists) {
        assert(ans.cost == d[full][s]);
        verifyRoute(G, ans.vertices, ans.edgeIds, false);
        assert(ans.vertices.front() == ans.vertices.back());
        long long sum = 0;
        for (int id : ans.edgeIds) {
            sum += G.edge(id).w;
        }
        assert(sum == ans.cost);
    }
    auto a = Euler().hierholzer(G);
    auto b = Euler().fleury(G);
    assert(a.exists == b.exists);
    if (b.exists) {
        verifyRoute(G, b.vertices, b.edgeIds, true);
    }
}

int main() {
    checkColoring(Graph(0), true);
    checkPlanarity(Graph(0));
    checkPostman(Graph(0));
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
            checkColoring(G, true);
            checkPlanarity(G);
            if (n <= 5) {
                checkApproximation(G);
            }
            graphs++;
        }
    }
    mt19937 rng(20261229);
    for (int t = 0; t < 300; t++) {
        int n = 1 + rng() % 8;
        Graph G(n), B(n), P(n);
        for (int u = 1; u <= n; u++) {
            for (int v = u + 1; v <= n; v++) {
                if (rng() % 2) {
                    G.addEdge(u, v);
                }
            }
        }
        for (int i = 0; i < 25; i++) {
            int u = 1 + rng() % n, v = 1 + rng() % n;
            if (u % 2 != v % 2) {
                B.addEdge(u, v);
            }
        }
        for (int i = 0; i < 8; i++) {
            int u = 1 + rng() % n, v = 1 + rng() % n;
            P.addEdge(u, v, rng() % 8);
        }
        checkColoring(G, true);
        checkColoring(B, false);
        checkApproximation(G);
        if (t < 60) {
            checkPlanarity(G);
        }
        checkPostman(P);
    }
    // Subdivision of K3,3; must remain nonplanar despite low average degree.
    Graph K(7);
    for (int u = 1; u <= 3; u++) {
        for (int v = 4; v <= 6; v++) {
            if (u == 1 && v == 4) {
                K.addEdge(1, 7);
                K.addEdge(7, 4);
            }
            else {
                K.addEdge(u, v);
            }
        }
    }
    assert(!Planarity().dmp(K));
    Graph star(22);
    for (int v = 2; v <= 22; v++) {
        star.addEdge(1, v);
    }
    bool thrown = false;
    try {
        Postman().chinesePostman(star);
    }
    catch (const length_error&) {
        thrown = true;
    }
    assert(thrown);
    cout << "Advanced graph algorithms passed (" << graphs << " simple graphs, 300 random batches)\n";
}
