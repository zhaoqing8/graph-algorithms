#include "graph/ShortestPaths.hpp"
#include "graph/Arithmetic.hpp"
#include <algorithm>
#include <functional>
#include <queue>
#include <stdexcept>
#include <utility>

using namespace std;
using graph_detail::add;
using graph_detail::sub;
using graph_detail::distanceAdd;

namespace {
void checkWeights(const Graph& G) {
    for (const auto& e : G.allEdges()) {
        if (e.w == ShortestPaths::INF) {
            throw invalid_argument("edge weight equals reserved INF sentinel");
        }
    }
}
}

// Priority queue relaxation adapted from 8.1.cpp and 8.2.cpp.
PathResult ShortestPaths::dijkstra(
    const Graph& G, int s, const vector<long long>& h
) {
    G.checkVertex(s);
    int n = G.size();
    PathResult ans;
    ans.d.assign(n + 1, INF);
    ans.parent.assign(n + 1, 0);
    auto& d = ans.d;
    priority_queue<pair<long long, int>, vector<pair<long long, int>>,
                   greater<pair<long long, int>>> Q;
    d[s] = 0;
    Q.push({d[s], s});
    while (!Q.empty()) {
        auto [dist, u] = Q.top();
        Q.pop();
        if (dist > d[u]) {
            continue;
        }
        for (auto [v, id] : G.neighbors(u)) {
            long long w = G.edge(id).w;
            if (!h.empty()) {
                w = sub(add(w, h[u]), h[v]);
            }
            if (w < 0) {
                throw invalid_argument("negative weight in Dijkstra");
            }
            long long val = distanceAdd(d[u], w);
            if (d[v] > val) {
                d[v] = val;
                ans.parent[v] = u;
                Q.push({d[v], v});
            }
        }
    }
    return ans;
}

PathResult ShortestPaths::dijkstra(const Graph& G, int s) const {
    checkWeights(G);
    for (const auto& e : G.allEdges()) {
        if (e.w < 0) {
            throw invalid_argument("Dijkstra requires nonnegative weights");
        }
    }
    return dijkstra(G, s, {});
}

PathResult ShortestPaths::bellmanFord(const Graph& G, int s) const {
    G.checkVertex(s);
    checkWeights(G);
    int n = G.size();
    PathResult ans;
    ans.d.assign(n + 1, INF);
    ans.parent.assign(n + 1, 0);
    ans.d[s] = 0;
    for (int i = 1; i <= n; i++) {
        bool changed = false;
        for (int u = 1; u <= n; u++) {
            if (ans.d[u] == INF) {
                continue;
            }
            for (auto [v, id] : G.neighbors(u)) {
                long long val = distanceAdd(ans.d[u], G.edge(id).w);
                if (ans.d[v] > val) {
                    ans.d[v] = val;
                    ans.parent[v] = u;
                    changed = true;
                }
            }
        }
        if (!changed) {
            break;
        }
        if (i == n) {
            return {true, {}, {}};
        }
    }
    return ans;
}

vector<int> ShortestPaths::topologicalOrder(const Graph& G) const {
    if (!G.isDirected()) {
        throw invalid_argument("topological order requires a directed graph");
    }
    int n = G.size();
    vector<int> in(n + 1, 0), ans;
    for (const auto& e : G.allEdges()) {
        in[e.v]++;
    }
    queue<int> Q;
    for (int u = 1; u <= n; u++) {
        if (in[u] == 0) {
            Q.push(u);
        }
    }
    while (!Q.empty()) {
        int u = Q.front();
        Q.pop();
        ans.push_back(u);
        for (auto [v, id] : G.neighbors(u)) {
            if (--in[v] == 0) {
                Q.push(v);
            }
        }
    }
    if (ans.size() != static_cast<size_t>(n)) {
        throw invalid_argument("graph contains a directed cycle");
    }
    return ans;
}

PathResult ShortestPaths::dagShortestPaths(const Graph& G, int s) const {
    G.checkVertex(s);
    checkWeights(G);
    auto order = topologicalOrder(G);
    PathResult ans;
    ans.d.assign(G.size() + 1, INF);
    ans.parent.assign(G.size() + 1, 0);
    ans.d[s] = 0;
    for (int u : order) {
        if (ans.d[u] == INF) {
            continue;
        }
        for (auto [v, id] : G.neighbors(u)) {
            long long val = distanceAdd(ans.d[u], G.edge(id).w);
            if (ans.d[v] > val) {
                ans.d[v] = val;
                ans.parent[v] = u;
            }
        }
    }
    return ans;
}

AllPairsResult ShortestPaths::floydWarshall(const Graph& G) const {
    checkWeights(G);
    int n = G.size();
    vector<vector<long long>> d(n + 1, vector<long long>(n + 1, INF));
    for (int u = 1; u <= n; u++) {
        d[u][u] = 0;
        for (auto [v, id] : G.neighbors(u)) {
            d[u][v] = min(d[u][v], G.edge(id).w);
        }
        if (d[u][u] < 0) {
            return {true, {}};
        }
    }
    for (int k = 1; k <= n; k++) {
        for (int i = 1; i <= n; i++) {
            if (d[i][k] == INF) {
                continue;
            }
            for (int j = 1; j <= n; j++) {
                if (d[k][j] != INF) {
                    d[i][j] = min(d[i][j], distanceAdd(d[i][k], d[k][j]));
                }
            }
        }
        for (int u = 1; u <= n; u++) {
            if (d[u][u] < 0) {
                return {true, {}};
            }
        }
    }
    return {false, d};
}

// Adapted from 8.2.cpp. h initially zero models the super-source.
AllPairsResult ShortestPaths::johnson(const Graph& G) const {
    checkWeights(G);
    int n = G.size();
    vector<long long> h(n + 1, 0);
    for (int i = 1; i <= n; i++) {
        bool changed = false;
        for (int u = 1; u <= n; u++) {
            for (auto [v, id] : G.neighbors(u)) {
                long long val = distanceAdd(h[u], G.edge(id).w);
                if (h[v] > val) {
                    h[v] = val;
                    changed = true;
                }
            }
        }
        if (!changed) {
            break;
        }
        if (i == n) {
            return {true, {}};
        }
    }
    vector<vector<long long>> d(n + 1, vector<long long>(n + 1, INF));
    for (int i = 1; i <= n; i++) {
        d[i] = dijkstra(G, i, h).d;
        for (int j = 1; j <= n; j++) {
            if (d[i][j] != INF) {
                d[i][j] = distanceAdd(sub(d[i][j], h[i]), h[j]);
            }
        }
    }
    return {false, d};
}

// TC 25.1: repeated min-plus matrix multiplication.
// Allow zero-length walks and reach a bound of at least n edges so a
// negative cycle anywhere is detected by a negative diagonal entry.
AllPairsResult ShortestPaths::repeatedSquaring(const Graph& G) const {
    checkWeights(G);
    int n = G.size();
    vector<vector<long long>> d(n + 1, vector<long long>(n + 1, INF));
    for (int u = 1; u <= n; u++) {
        d[u][u] = 0;
        for (auto [v, id] : G.neighbors(u)) {
            d[u][v] = min(d[u][v], G.edge(id).w);
        }
        if (d[u][u] < 0) {
            return {true, {}};
        }
    }
    for (long long bound = 1; bound < n; bound *= 2) {
        vector<vector<long long>> L(n + 1, vector<long long>(n + 1, INF));
        for (int i = 1; i <= n; i++) {
            for (int k = 1; k <= n; k++) {
                if (d[i][k] == INF) {
                    continue;
                }
                for (int j = 1; j <= n; j++) {
                    if (d[k][j] != INF) {
                        L[i][j] = min(L[i][j], distanceAdd(d[i][k], d[k][j]));
                    }
                }
            }
        }
        d = std::move(L);
        for (int u = 1; u <= n; u++) {
            if (d[u][u] < 0) {
                return {true, {}};
            }
        }
    }
    return {false, d};
}

// Adapted from 11.2.cpp, Graph::bottleneck, generalized to all pairs.
vector<vector<long long>> ShortestPaths::bottleneck(const Graph& G) const {
    checkWeights(G);
    int n = G.size();
    vector<vector<long long>> d(n + 1, vector<long long>(n + 1, INF));
    for (int u = 1; u <= n; u++) {
        d[u][u] = 0;
        for (auto [v, id] : G.neighbors(u)) {
            long long w = G.edge(id).w;
            if (w < 0) {
                throw invalid_argument("bottleneck currently requires nonnegative weights");
            }
            d[u][v] = min(d[u][v], w);
        }
    }
    for (int k = 1; k <= n; k++) {
        for (int i = 1; i <= n; i++) {
            for (int j = 1; j <= n; j++) {
                d[i][j] = min(d[i][j], max(d[i][k], d[k][j]));
            }
        }
    }
    return d;
}

vector<vector<bool>> ShortestPaths::transitiveClosure(const Graph& G) const {
    int n = G.size();
    vector<vector<bool>> r(n + 1, vector<bool>(n + 1, false));
    for (int u = 1; u <= n; u++) {
        r[u][u] = true;
        for (auto [v, id] : G.neighbors(u)) {
            r[u][v] = true;
        }
    }
    for (int k = 1; k <= n; k++) {
        for (int i = 1; i <= n; i++) {
            if (r[i][k]) {
                for (int j = 1; j <= n; j++) {
                    r[i][j] = r[i][j] || r[k][j];
                }
            }
        }
    }
    return r;
}
