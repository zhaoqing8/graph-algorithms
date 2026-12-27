#include "graph/Connectivity.hpp"
#include "graph/MaxFlow.hpp"
#include "graph/Traversal.hpp"

#include <algorithm>
#include <functional>
#include <limits>
#include <stdexcept>

using namespace std;

// Adapted from 3.1.cpp: GraphAlgorithms::dfs and articulation_points.
// Parent edge IDs preserve correctness when parallel edges exist.
void Connectivity::DFSCV(
    const Graph& G,
    int u,
    int parentEdge,
    int& timer,
    vector<int>& dfn,
    vector<int>& low,
    vector<bool>& iscut,
    vector<int>& bridges
) {
    dfn[u] = low[u] = ++timer;
    int child = 0;
    for (auto [v, id] : G.neighbors(u)) {
        if (id == parentEdge) {
            continue;
        }
        else if (dfn[v] == 0) {
            child++;
            DFSCV(G, v, id, timer, dfn, low, iscut, bridges);
            low[u] = min(low[u], low[v]);
            if (parentEdge != -1 && low[v] >= dfn[u]) {
                iscut[u] = true;
            }
            else if (parentEdge == -1 && child >= 2) {
                iscut[u] = true;
            }
            if (low[v] > dfn[u]) {
                bridges.push_back(id);
            }
        }
        else {
            low[u] = min(low[u], dfn[v]);
        }
    }
}

CutResult Connectivity::cutVerticesAndBridges(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("cutVerticesAndBridges requires an undirected graph");
    }
    int n = G.size();
    vector<int> dfn(n + 1, 0);
    vector<int> low(n + 1, 0);
    int timer = 0;
    vector<bool> iscut(n + 1, false);
    CutResult ans;
    for (int s = 1; s <= n; s++) {
        if (dfn[s] == 0) {
            DFSCV(G, s, -1, timer, dfn, low, iscut, ans.bridges);
        }
    }
    for (int i = 1; i <= n; i++) {
        if (iscut[i]) {
            ans.cutVertices.push_back(i);
        }
    }
    return ans;
}

// Adapted from 5.1.cpp; retain the vertex stack and low-link boundary.
void Connectivity::DFSBlk(
    const Graph& G,
    int u,
    int parentEdge,
    int& timer,
    vector<int>& dfn,
    vector<int>& low,
    vector<int>& st,
    vector<vector<int>>& bcc
) {
    dfn[u] = low[u] = ++timer;
    st.push_back(u);
    for (auto [v, id] : G.neighbors(u)) {
        if (id == parentEdge || v == u) {
            continue;
        }
        if (dfn[v] == 0) {
            DFSBlk(G, v, id, timer, dfn, low, st, bcc);
            low[u] = min(low[u], low[v]);
            if (low[v] >= dfn[u]) {
                vector<int> comp;
                while (true) {
                    int x = st.back();
                    st.pop_back();
                    comp.push_back(x);
                    if (x == v) {
                        break;
                    }
                }
                comp.push_back(u);
                bcc.push_back(comp);
            }
        }
        else {
            low[u] = min(low[u], dfn[v]);
        }
    }
}

vector<vector<int>> Connectivity::blocks(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("blocks requires an undirected graph");
    }
    int n = G.size();
    vector<int> dfn(n + 1, 0), low(n + 1, 0), st;
    vector<vector<int>> bcc;
    int timer = 0;
    for (int u = 1; u <= n; u++) {
        if (dfn[u] == 0) {
            size_t count = bcc.size();
            DFSBlk(G, u, -1, timer, dfn, low, st, bcc);
            st.pop_back();
            if (bcc.size() == count) {
                bcc.push_back({u});
            }
        }
    }
    return bcc;
}

// Adapted from 10.2.cpp. Return the actual SCCs, including singletons.
void Connectivity::DFSSCC(
    const Graph& G,
    int u,
    int& timer,
    vector<int>& d,
    vector<int>& low,
    vector<int>& S,
    vector<bool>& inS,
    vector<vector<int>>& scc
) {
    d[u] = low[u] = ++timer;
    S.push_back(u);
    inS[u] = true;
    for (auto [v, id] : G.neighbors(u)) {
        if (d[v] == 0) {
            DFSSCC(G, v, timer, d, low, S, inS, scc);
            low[u] = min(low[u], low[v]);
        }
        else if (inS[v]) {
            low[u] = min(low[u], d[v]);
        }
    }
    if (low[u] == d[u]) {
        vector<int> comp;
        while (true) {
            int v = S.back();
            S.pop_back();
            inS[v] = false;
            comp.push_back(v);
            if (v == u) {
                break;
            }
        }
        scc.push_back(comp);
    }
}

vector<vector<int>> Connectivity::tarjan(const Graph& G) const {
    if (!G.isDirected()) {
        throw invalid_argument("tarjan requires a directed graph");
    }
    int n = G.size();
    vector<int> d(n + 1, 0), low(n + 1, 0), S;
    vector<bool> inS(n + 1, false);
    vector<vector<int>> scc;
    int timer = 0;
    for (int s = 1; s <= n; s++) {
        if (d[s] == 0) {
            DFSSCC(G, s, timer, d, low, S, inS, scc);
        }
    }
    return scc;
}

vector<vector<int>> Connectivity::weaklyConnectedComponents(const Graph& G) const {
    Graph H(G.size());
    for (auto [u, v, w] : G.allEdges()) {
        H.addEdge(u, v, w);
    }
    return Traversal().connectedComponents(H);
}

// CH 7.3: orient DFS tree edges away from the root and non-tree
// edges toward ancestors. A connected undirected graph must have no bridge.
OrientationResult Connectivity::strongOrientation(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("strongOrientation requires an undirected graph");
    }
    int n = G.size();
    if (n == 0) {
        return {true, {}};
    }
    if (Traversal().connectedComponents(G).size() != 1 ||
        !cutVerticesAndBridges(G).bridges.empty()) {
        return {false, {}};
    }
    vector<bool> visited(n + 1, false), used(G.edgeCount(), false);
    vector<Edge> arcs(G.edgeCount());
    function<void(int)> DFS = [&](int u) {
        visited[u] = true;
        for (auto [v, id] : G.neighbors(u)) {
            if (!used[id]) {
                used[id] = true;
                arcs[id] = {u, v, G.edge(id).w};
                if (!visited[v]) {
                    DFS(v);
                }
            }
        }
    };
    DFS(1);
    return {true, arcs};
}

// Global edge connectivity via unit-capacity cuts from a fixed root.
int Connectivity::edgeConnectivity(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("edgeConnectivity requires an undirected graph");
    }
    int n = G.size();
    if (n <= 1) {
        return 0;
    }
    FlowNetwork N(n);
    for (auto [u, v, w] : G.allEdges()) {
        if (u != v) {
            N.addArc(u, v, 1);
            N.addArc(v, u, 1);
        }
    }
    long long ans = G.edgeCount();
    for (int t = 2; t <= n && ans > 0; t++) {
        ans = min(ans, MaxFlow().edmondsKarp(N, 1, t).value);
    }
    return static_cast<int>(ans);
}

// Global vertex connectivity via vertex splitting for all nonadjacent pairs.
int Connectivity::vertexConnectivity(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("vertexConnectivity requires an undirected graph");
    }
    int n = G.size();
    if (n <= 1) {
        return 0;
    }
    if (n > numeric_limits<int>::max() / 2) {
        throw length_error("vertex splitting exceeds supported vertex count");
    }
    if (Traversal().connectedComponents(G).size() > 1) {
        return 0;
    }
    vector<vector<bool>> adj(n + 1, vector<bool>(n + 1, false));
    FlowNetwork N(2 * n);
    for (int u = 1; u <= n; u++) {
        N.addArc(u, u + n, 1);
    }
    for (auto [u, v, w] : G.allEdges()) {
        if (u != v && !adj[u][v]) {
            adj[u][v] = adj[v][u] = true;
            N.addArc(u + n, v, n);
            N.addArc(v + n, u, n);
        }
    }
    long long ans = n - 1;
    for (int u = 1; u <= n; u++) {
        for (int v = u + 1; v <= n; v++) {
            if (!adj[u][v]) {
                ans = min(ans, MaxFlow().edmondsKarp(N, u + n, v).value);
            }
        }
    }
    return static_cast<int>(ans);
}
