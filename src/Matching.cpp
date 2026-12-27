#include "graph/Matching.hpp"
#include "graph/Traversal.hpp"
#include <algorithm>
#include <queue>
#include <stdexcept>

using namespace std;

MatchingResult Matching::makeResult(const Graph& G, const vector<int>& match) {
    MatchingResult ans{0, match, {}};
    for (int u = 1; u <= G.size(); u++) {
        if (match[u] > u) {
            for (auto [v, id] : G.neighbors(u)) {
                if (v == match[u]) {
                    ans.edgeIds.push_back(id);
                    ans.count++;
                    break;
                }
            }
        }
    }
    return ans;
}

// Bipartite augmenting path; equivalent to DFSAP in 11.2.cpp,
// specialized to always recurse from the left part.
bool Matching::DFSAP(const Graph& G, int u, vector<bool>& visited,
                    vector<int>& match) {
    for (auto [v, id] : G.neighbors(u)) {
        if (!visited[v]) {
            visited[v] = true;
            if (match[v] == 0 || DFSAP(G, match[v], visited, match)) {
                match[u] = v;
                match[v] = u;
                return true;
            }
        }
    }
    return false;
}

MatchingResult Matching::hungarian(const Graph& G) const {
    auto bpt = Traversal().isBipartite(G);
    if (!bpt.bipartite) {
        throw invalid_argument("Hungarian augmenting path requires a bipartite graph");
    }
    int n = G.size();
    vector<int> match(n + 1, 0);
    for (int u = 1; u <= n; u++) {
        if (bpt.color[u] == 1 && match[u] == 0) {
            vector<bool> visited(n + 1, false);
            DFSAP(G, u, visited, match);
        }
    }
    return makeResult(G, match);
}

// Adapted from 5.2.cpp: BFS layers of alternating paths, DFS of shortest
// augmenting paths. The layer array now uses the original vertex numbers.
bool Matching::HKBFS(
    const Graph& G,
    const vector<int>& color,
    const vector<int>& match,
    vector<int>& d,
    int& D
) {
    int n = G.size();
    queue<int> Q;
    d.assign(n + 1, -1);
    D = n;
    for (int u = 1; u <= n; u++) {
        if (color[u] == 1 && match[u] == 0) {
            d[u] = 0;
            Q.push(u);
        }
    }
    while (!Q.empty()) {
        int u = Q.front();
        Q.pop();
        if (d[u] >= D) {
            continue;
        }
        for (auto [v, id] : G.neighbors(u)) {
            int w = match[v];
            if (w == 0) {
                D = min(D, d[u] + 1);
            }
            else if (d[w] == -1) {
                d[w] = d[u] + 1;
                Q.push(w);
            }
        }
    }
    return D < n;
}

bool Matching::HKDFS(
    const Graph& G,
    int u,
    vector<int>& match,
    vector<int>& d,
    int D,
    vector<size_t>& pos
) {
    const auto& adj = G.neighbors(u);
    while (pos[u] < adj.size()) {
        int v = adj[pos[u]++].v;
        int w = match[v];
        if ((w == 0 && d[u] + 1 == D) ||
            (w != 0 && d[w] == d[u] + 1 && d[w] < D &&
             HKDFS(G, w, match, d, D, pos))) {
            match[u] = v;
            match[v] = u;
            return true;
        }
    }
    d[u] = -1;
    return false;
}

MatchingResult Matching::hopcroftKarp(const Graph& G) const {
    auto bpt = Traversal().isBipartite(G);
    if (!bpt.bipartite) {
        throw invalid_argument("Hopcroft-Karp requires a bipartite graph");
    }
    int n = G.size();
    vector<int> match(n + 1, 0), d;
    int D;
    while (HKBFS(G, bpt.color, match, d, D)) {
        vector<size_t> pos(n + 1, 0);
        for (int u = 1; u <= n; u++) {
            if (bpt.color[u] == 1 && match[u] == 0 && d[u] == 0) {
                HKDFS(G, u, match, d, D, pos);
            }
        }
    }
    return makeResult(G, match);
}

// The following four helpers preserve the Blossom structure of 13.1.cpp.
void Matching::markPath(
    int B, int u, int v,
    const vector<int>& match,
    vector<int>& parent,
    const vector<int>& base,
    vector<bool>& blossom
) {
    int i = u;
    int child = v;
    while (base[i] != B) {
        blossom[base[i]] = true;
        blossom[base[match[i]]] = true;
        parent[i] = child;
        child = match[i];
        i = parent[match[i]];
    }
    int j = v;
    child = u;
    while (base[j] != B) {
        blossom[base[j]] = true;
        blossom[base[match[j]]] = true;
        parent[j] = child;
        child = match[j];
        j = parent[match[j]];
    }
}

int Matching::lca(
    int n, int u, int v,
    const vector<int>& match,
    const vector<int>& parent,
    const vector<int>& base
) {
    vector<bool> q(n + 1, false);
    int i = u;
    while (i != 0) {
        i = base[i];
        q[i] = true;
        i = parent[match[i]];
    }
    int j = v;
    while (j != 0) {
        j = base[j];
        if (q[j]) {
            return j;
        }
        j = parent[match[j]];
    }
    throw logic_error("blossom has no common ancestor");
}

int Matching::findPath(
    int n, int x,
    const vector<vector<int>>& adj,
    const vector<int>& match,
    vector<int>& parent
) {
    vector<bool> d(n + 1, false);
    queue<int> Q;
    parent.assign(n + 1, 0);
    vector<int> base(n + 1);
    for (int i = 0; i <= n; i++) {
        base[i] = i;
    }
    Q.push(x);
    d[x] = true;
    while (!Q.empty()) {
        int u = Q.front();
        Q.pop();
        for (int v : adj[u]) {
            if (base[v] != base[u] && match[v] != u) {
                if (!d[v] && parent[v] == 0) {
                    parent[v] = u;
                    if (match[v] == 0) {
                        return v;
                    }
                    d[match[v]] = true;
                    Q.push(match[v]);
                }
                else if (d[v]) {
                    vector<bool> blossom(n + 1, false);
                    int B = lca(n, u, v, match, parent, base);
                    markPath(B, u, v, match, parent, base, blossom);
                    for (int i = 1; i <= n; i++) {
                        if (blossom[base[i]]) {
                            base[i] = B;
                            if (!d[i]) {
                                d[i] = true;
                                Q.push(i);
                            }
                        }
                    }
                }
            }
        }
    }
    return 0;
}

void Matching::augment(int x, vector<int>& match, const vector<int>& parent) {
    int i = x;
    while (i != 0) {
        int j = match[parent[i]];
        match[i] = parent[i];
        match[parent[i]] = i;
        i = j;
    }
}

MatchingResult Matching::blossom(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("Blossom requires an undirected graph");
    }
    int n = G.size();
    vector<vector<int>> adj(n + 1);
    vector<int> match(n + 1, 0), parent;
    for (int u = 1; u <= n; u++) {
        for (auto [v, id] : G.neighbors(u)) {
            if (u != v) {
                adj[u].push_back(v);
            }
        }
    }
    for (int j = 1; j <= n; j++) {
        if (match[j] == 0) {
            int x = findPath(n, j, adj, match, parent);
            augment(x, match, parent);
        }
    }
    return makeResult(G, match);
}

EdgeCoverResult Matching::minimumEdgeCover(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("edge cover requires an undirected graph");
    }
    for (const auto& e : G.allEdges()) {
        if (e.u == e.v) {
            throw invalid_argument("edge cover currently requires a loopless graph");
        }
    }
    for (int u = 1; u <= G.size(); u++) {
        if (G.neighbors(u).empty()) {
            return {false, {}};
        }
    }
    auto result = blossom(G);
    vector<int> ids = result.edgeIds;
    for (int u = 1; u <= G.size(); u++) {
        if (result.match[u] == 0) {
            ids.push_back(G.neighbors(u).front().id);
        }
    }
    return {true, ids};
}
