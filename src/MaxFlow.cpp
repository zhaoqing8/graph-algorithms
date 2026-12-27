#include "graph/MaxFlow.hpp"
#include "graph/Arithmetic.hpp"
#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>

using namespace std;

FlowNetwork::FlowNetwork(int n) : G(n, true) {
}

int FlowNetwork::addArc(int u, int v, long long capacity) {
    if (capacity < 0) {
        throw invalid_argument("negative capacity");
    }
    return G.addEdge(u, v, capacity);
}

const Graph& FlowNetwork::graph() const {
    return G;
}

namespace {
struct ResidualEdge {
    int v;
    long long r;
};

struct Residual {
    vector<ResidualEdge> edges;
    vector<vector<size_t>> adj;
    explicit Residual(const Graph& G) : adj(G.size() + 1) {
        for (auto [u, v, w] : G.allEdges()) {
            size_t id = edges.size();
            adj[u].push_back(id);
            adj[v].push_back(id + 1);
            edges.push_back({v, w});
            edges.push_back({u, 0});
        }
    }

    bool DFS(int u, int t, vector<bool>& visited, vector<size_t>& parent) const {
        visited[u] = true;
        if (u == t) {
            return true;
        }
        for (size_t id : adj[u]) {
            int v = edges[id].v;
            if (edges[id].r > 0 && !visited[v]) {
                parent[v] = id;
                if (DFS(v, t, visited, parent)) {
                    return true;
                }
            }
        }
        return false;
    }

    bool BFS(int s, int t, vector<bool>& visited, vector<size_t>& parent) const {
        queue<int> Q;
        Q.push(s);
        visited[s] = true;
        while (!Q.empty()) {
            int u = Q.front();
            Q.pop();
            if (u == t) {
                return true;
            }
            for (size_t id : adj[u]) {
                int v = edges[id].v;
                if (edges[id].r > 0 && !visited[v]) {
                    visited[v] = true;
                    parent[v] = id;
                    Q.push(v);
                }
            }
        }
        return false;
    }
};
}

// DFS augmentation from 11.1.cpp and BFS augmentation from test.py,
// using paired residual arc IDs instead of capacity matrices.
FlowResult MaxFlow::solve(const FlowNetwork& network, int s, int t, bool bfs) {
    const Graph& G = network.graph();
    G.checkVertex(s);
    G.checkVertex(t);
    if (s == t) {
        throw invalid_argument("source and sink must be distinct");
    }
    int n = G.size();
    Residual R(G);
    vector<size_t> parent(n + 1);
    vector<bool> visited(n + 1, false);
    long long F = 0;
    while (bfs ? R.BFS(s, t, visited, parent) : R.DFS(s, t, visited, parent)) {
        long long minr = numeric_limits<long long>::max();
        for (int v = t; v != s; v = R.edges[parent[v] ^ 1].v) {
            minr = min(minr, R.edges[parent[v]].r);
        }
        F = graph_detail::add(F, minr);
        for (int v = t; v != s; v = R.edges[parent[v] ^ 1].v) {
            size_t id = parent[v];
            R.edges[id].r -= minr;
            R.edges[id ^ 1].r += minr;
        }
        fill(visited.begin(), visited.end(), false);
    }
    vector<long long> flow(G.edgeCount(), 0);
    for (int id = 0; id < G.edgeCount(); id++) {
        flow[id] = G.edge(id).w - R.edges[2 * static_cast<size_t>(id)].r;
    }
    return {F, flow, visited};
}

FlowResult MaxFlow::fordFulkerson(const FlowNetwork& network, int s, int t) const {
    return solve(network, s, t, false);
}

FlowResult MaxFlow::edmondsKarp(const FlowNetwork& network, int s, int t) const {
    return solve(network, s, t, true);
}
