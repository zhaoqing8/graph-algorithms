#include "graph/GraphOperations.hpp"
#include <functional>
#include <limits>
#include <stdexcept>

using namespace std;

Graph GraphOperations::transpose(const Graph& G) const {
    if (!G.isDirected()) {
        return G;
    }
    Graph H(G.size(), true);
    for (auto [u, v, w] : G.allEdges()) {
        H.addEdge(v, u, w);
    }
    return H;
}

vector<vector<int>> GraphOperations::adjacencyMatrix(const Graph& G) const {
    int n = G.size();
    vector<vector<int>> A(n + 1, vector<int>(n + 1, 0));
    for (int u = 1; u <= n; u++) {
        for (auto [v, id] : G.neighbors(u)) {
            if (A[u][v] == std::numeric_limits<int>::max()) {
                throw overflow_error("adjacency multiplicity overflow");
            }
            A[u][v]++;
        }
    }
    return A;
}

Graph GraphOperations::complement(const Graph& G) const {
    int n = G.size();
    auto A = adjacencyMatrix(G);
    Graph H(n, G.isDirected());
    for (int u = 1; u <= n; u++) {
        for (int v = 1; v <= n; v++) {
            if (u == v) {
                if (A[u][v] != 0) {
                    throw invalid_argument("complement requires a simple graph");
                }
            }
            else if (A[u][v] > 1) {
                throw invalid_argument("complement requires a simple graph");
            }
            else if (A[u][v] == 0 && (G.isDirected() || u < v)) {
                H.addEdge(u, v);
            }
        }
    }
    return H;
}

bool GraphOperations::hasCycle(const Graph& G) const {
    int n = G.size();
    vector<int> state(n + 1, 0);
    function<bool(int, int)> DFS = [&](int u, int parentEdge) {
        state[u] = 1;
        for (auto [v, id] : G.neighbors(u)) {
            if (!G.isDirected() && id == parentEdge) {
                continue;
            }
            if (state[v] == 1) {
                return true;
            }
            if (state[v] == 0 && DFS(v, id)) {
                return true;
            }
        }
        state[u] = 2;
        return false;
    };
    for (int s = 1; s <= n; s++) {
        if (state[s] == 0 && DFS(s, -1)) {
            return true;
        }
    }
    return false;
}
