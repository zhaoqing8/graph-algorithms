#include "graph/SpanningTree.hpp"
#include "graph/Arithmetic.hpp"
#include <algorithm>
#include <functional>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <utility>

using namespace std;

DisjointSet::DisjointSet(int n) {
    if (n < 0) {
        throw invalid_argument("negative vertex count");
    }
    fa.resize(static_cast<size_t>(n) + 1);
    rank.assign(fa.size(), 0);
    iota(fa.begin(), fa.end(), 0);
}

int DisjointSet::find(int u) {
    if (u < 1 || static_cast<size_t>(u) >= fa.size()) {
        throw out_of_range("invalid vertex");
    }
    if (fa[u] != u) {
        fa[u] = find(fa[u]);
    }
    return fa[u];
}

bool DisjointSet::unite(int u, int v) {
    u = find(u);
    v = find(v);
    if (u == v) {
        return false;
    }
    if (rank[u] < rank[v]) {
        swap(u, v);
    }
    fa[v] = u;
    if (rank[u] == rank[v]) {
        rank[u]++;
    }
    return true;
}

// Prim adapted from 10.1.cpp and test.py for a minimum spanning forest.
TreeResult SpanningTree::prim(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("Prim requires an undirected graph");
    }
    int n = G.size();
    vector<bool> visited(n + 1, false);
    TreeResult ans{0, 0, {}};
    priority_queue<pair<long long, int>, vector<pair<long long, int>>,
                   greater<pair<long long, int>>> Q;
    for (int s = 1; s <= n; s++) {
        if (visited[s]) {
            continue;
        }
        ans.components++;
        visited[s] = true;
        for (auto [v, id] : G.neighbors(s)) {
            if (!visited[v]) {
                Q.push({G.edge(id).w, id});
            }
        }
        while (!Q.empty()) {
            auto [w, id] = Q.top();
            Q.pop();
            const auto& e = G.edge(id);
            int u = visited[e.u] ? e.v : e.u;
            if (visited[u]) {
                continue;
            }
            visited[u] = true;
            ans.weight = graph_detail::add(ans.weight, w);
            ans.edgeIds.push_back(id);
            for (auto [v, eid] : G.neighbors(u)) {
                if (!visited[v]) {
                    Q.push({G.edge(eid).w, eid});
                }
            }
        }
    }
    return ans;
}

TreeResult SpanningTree::kruskal(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("Kruskal requires an undirected graph");
    }
    vector<int> ids(G.edgeCount());
    iota(ids.begin(), ids.end(), 0);
    sort(ids.begin(), ids.end(), [&](int i, int j) {
        if (G.edge(i).w == G.edge(j).w) {
            return i < j;
        }
        return G.edge(i).w < G.edge(j).w;
    });
    DisjointSet dsu(G.size());
    TreeResult ans{0, G.size(), {}};
    for (int id : ids) {
        auto [u, v, w] = G.edge(id);
        if (dsu.unite(u, v)) {
            ans.edgeIds.push_back(id);
            ans.weight = graph_detail::add(ans.weight, w);
            ans.components--;
        }
    }
    return ans;
}
