#include "graph/Traversal.hpp"

#include <queue>
#include <stdexcept>

using namespace std;

void Traversal::DFS(const Graph& G, int u, vector<bool>& visited,
                    vector<int>& order) {
    visited[u] = true;
    order.push_back(u);
    for (auto [v, id] : G.neighbors(u)) {
        if (!visited[v]) {
            DFS(G, v, visited, order);
        }
    }
}

vector<int> Traversal::dfs(const Graph& G, int s) const {
    G.checkVertex(s);
    vector<bool> visited(G.size() + 1, false);
    vector<int> order;
    DFS(G, s, visited, order);
    return order;
}

BFSResult Traversal::bfs(const Graph& G, int s) const {
    G.checkVertex(s);
    int n = G.size();
    BFSResult ans;
    ans.d.assign(n + 1, -1);
    ans.parent.assign(n + 1, 0);
    queue<int> Q;
    ans.d[s] = 0;
    Q.push(s);
    while (!Q.empty()) {
        int u = Q.front();
        Q.pop();
        ans.order.push_back(u);
        for (auto [v, id] : G.neighbors(u)) {
            if (ans.d[v] == -1) {
                ans.d[v] = ans.d[u] + 1;
                ans.parent[v] = u;
                Q.push(v);
            }
        }
    }
    return ans;
}

vector<vector<int>> Traversal::connectedComponents(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("connectedComponents requires an undirected graph");
    }
    int n = G.size();
    vector<bool> visited(n + 1, false);
    vector<vector<int>> ans;
    for (int u = 1; u <= n; u++) {
        if (!visited[u]) {
            ans.emplace_back();
            DFS(G, u, visited, ans.back());
        }
    }
    return ans;
}

// Adapted from 3.1.cpp: GraphAlgorithms::is_bipartite.
BipartiteResult Traversal::isBipartite(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("isBipartite requires an undirected graph");
    }
    int n = G.size();
    queue<int> Q;
    vector<int> color(n + 1, -1);
    for (int start = 1; start <= n; start++) {
        if (color[start] == -1) {
            color[start] = 1;
            Q.push(start);
            while (!Q.empty()) {
                int u = Q.front();
                Q.pop();
                for (auto [v, id] : G.neighbors(u)) {
                    if (color[v] == -1) {
                        color[v] = 1 - color[u];
                        Q.push(v);
                    }
                    else if (color[v] == color[u]) {
                        return {false, {}};
                    }
                }
            }
        }
    }
    return {true, color};
}
