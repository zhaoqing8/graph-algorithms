#include "graph/Coloring.hpp"
#include "graph/Matching.hpp"
#include "graph/Traversal.hpp"
#include <algorithm>
#include <numeric>
#include <set>
#include <stdexcept>
#include <utility>

using namespace std;

namespace {
void checkLoopless(const Graph& G) {
    if (G.isDirected()) {
        throw invalid_argument("coloring requires an undirected graph");
    }
    for (const auto& e : G.allEdges()) {
        if (e.u == e.v) {
            throw invalid_argument("coloring requires a loopless graph");
        }
    }
}
}

ColoringResult Coloring::greedyVertex(const Graph& G) const {
    checkLoopless(G);
    int n = G.size();
    vector<int> order(n), color(n + 1, 0);
    iota(order.begin(), order.end(), 1);
    sort(order.begin(), order.end(), [&](int u, int v) {
        auto du = G.neighbors(u).size(), dv = G.neighbors(v).size();
        return du == dv ? u < v : du > dv;
    });
    int count = 0;
    for (int u : order) {
        vector<bool> used(G.neighbors(u).size() + 2, false);
        for (auto [v, id] : G.neighbors(u)) {
            if (static_cast<size_t>(color[v]) < used.size()) {
                used[color[v]] = true;
            }
        }
        int c = 1;
        while (used[c]) {
            c++;
        }
        color[u] = c;
        count = max(count, c);
    }
    return {count, color};
}

// CH 9.2: find two matchings saturating the maximum-degree vertices
// of the two parts, then merge their common edges and alternating components.
vector<int> Coloring::MDMatching(
    const Graph& G, const vector<int>& ids, const vector<int>& d,
    int delta, const vector<int>& part
) {
    int n = G.size();
    auto sideMatching = [&](int side) {
        Graph H(n);
        vector<int> original;
        for (int id : ids) {
            auto [u, v, w] = G.edge(id);
            int x = part[u] == side ? u : v;
            if (d[x] == delta) {
                H.addEdge(u, v);
                original.push_back(id);
            }
        }
        auto result = Matching().hopcroftKarp(H);
        vector<int> M;
        for (int id : result.edgeIds) {
            M.push_back(original[id]);
        }
        return M;
    };

    auto M1 = sideMatching(0), M2 = sideMatching(1);
    // Sparse representation; do not scan all original edges in a recursive call.
    vector<vector<pair<int, int>>> adj(n + 1);
    vector<int> mark(G.edgeCount(), 0);
    vector<int> ans;
    for (int id : M1) {
        mark[id] |= 1;
    }
    for (int id : M2) {
        mark[id] |= 2;
    }
    vector<int> degree1(n + 1, 0), degree2(n + 1, 0);
    for (int id : ids) {
        auto [u, v, w] = G.edge(id);
        if (mark[id] & 1) {
            degree1[u]++;
            degree1[v]++;
        }
        if (mark[id] & 2) {
            degree2[u]++;
            degree2[v]++;
        }
        if (mark[id] == 3) {
            ans.push_back(id);
        }
        else if (mark[id] != 0) {
            adj[u].push_back({v, id});
            adj[v].push_back({u, id});
        }
    }
    vector<bool> visited(n + 1, false);
    for (int s = 1; s <= n; s++) {
        if (visited[s] || adj[s].empty()) {
            continue;
        }
        vector<int> st{s}, component;
        visited[s] = true;
        int need = 0;
        while (!st.empty()) {
            int u = st.back();
            st.pop_back();
            if (d[u] == delta) {
                if (degree1[u] == 0) {
                    need |= 2;
                }
                if (degree2[u] == 0) {
                    need |= 1;
                }
            }
            for (auto [v, id] : adj[u]) {
                if (u < v) {
                    component.push_back(id);
                }
                if (!visited[v]) {
                    visited[v] = true;
                    st.push_back(v);
                }
            }
        }
        if (need == 3) {
            throw logic_error("incompatible alternating matching component");
        }
        int pick = need == 2 ? 2 : 1;
        for (int id : component) {
            if (mark[id] == pick) {
                ans.push_back(id);
            }
        }
    }
    return ans;
}

// CH 9.3: add a temporary vertex to odd-degree vertices, obtain Euler
// circuits, and alternate edges. A circuit without the temporary vertex
// has even length since the original graph is bipartite.
void Coloring::EulerPartition(
    const Graph& G, const vector<int>& ids, vector<int>& E1, vector<int>& E2
) {
    int n = G.size();
    Graph H(n + 1);
    vector<int> original;
    for (int id : ids) {
        auto [u, v, w] = G.edge(id);
        H.addEdge(u, v);
        original.push_back(id);
    }
    for (int u = 1; u <= n; u++) {
        if (H.neighbors(u).size() % 2 == 1) {
            H.addEdge(u, n + 1);
            original.push_back(-1);
        }
    }
    vector<bool> used(H.edgeCount(), false);
    vector<size_t> pos(n + 2, 0);
    // Start at the temporary vertex so possible odd circuit length
    // does not create a same-color pair at an original vertex.
    for (int s = n + 1; s >= 1; s--) {
        vector<int> st{s}, incoming{-1}, circuit;
        while (!st.empty()) {
            int u = st.back();
            const auto& adj = H.neighbors(u);
            while (pos[u] < adj.size() && used[adj[pos[u]].id]) {
                pos[u]++;
            }
            if (pos[u] == adj.size()) {
                if (incoming.back() != -1) {
                    circuit.push_back(incoming.back());
                }
                st.pop_back();
                incoming.pop_back();
            }
            else {
                auto [v, id] = adj[pos[u]++];
                used[id] = true;
                st.push_back(v);
                incoming.push_back(id);
            }
        }
        reverse(circuit.begin(), circuit.end());
        for (size_t i = 0; i < circuit.size(); i++) {
            int id = original[circuit[i]];
            if (id != -1) {
                (i % 2 == 0 ? E1 : E2).push_back(id);
            }
        }
    }
}

void Coloring::DCEC(
    const Graph& G, const vector<int>& ids, const vector<int>& part,
    ColoringResult& ans
) {
    if (ids.empty()) {
        return;
    }
    vector<int> d(G.size() + 1, 0);
    int delta = 0;
    for (int id : ids) {
        auto [u, v, w] = G.edge(id);
        delta = max(delta, ++d[u]);
        delta = max(delta, ++d[v]);
    }
    if (delta == 1) {
        ans.colors++;
        for (int id : ids) {
            ans.color[id] = ans.colors;
        }
        return;
    }
    vector<int> rest;
    if (delta % 2 == 1) {
        auto M = MDMatching(G, ids, d, delta, part);
        ans.colors++;
        for (int id : M) {
            ans.color[id] = ans.colors;
        }
        for (int id : ids) {
            if (ans.color[id] == 0) {
                rest.push_back(id);
            }
        }
    }
    else {
        rest = ids;
    }
    vector<int> E1, E2;
    EulerPartition(G, rest, E1, E2);
    DCEC(G, E1, part, ans);
    DCEC(G, E2, part, ans);
}

ColoringResult Coloring::bipartiteEdge(const Graph& G) const {
    auto bpt = Traversal().isBipartite(G);
    if (!bpt.bipartite) {
        throw invalid_argument("DCEC requires a bipartite graph");
    }
    ColoringResult ans{0, vector<int>(G.edgeCount(), 0)};
    vector<int> ids(G.edgeCount());
    iota(ids.begin(), ids.end(), 0);
    DCEC(G, ids, bpt.color, ans);
    return ans;
}

// CH 9.4: Misra-Gries maximal fan, two-color interchange, rotation.
ColoringResult Coloring::mishraGries(const Graph& G) const {
    checkLoopless(G);
    int n = G.size(), m = G.edgeCount(), delta = 0;
    set<pair<int, int>> uniqueEdges;
    for (auto [u, v, w] : G.allEdges()) {
        if (!uniqueEdges.insert(minmax(u, v)).second) {
            throw invalid_argument("Misra-Gries requires a simple graph");
        }
    }
    for (int u = 1; u <= n; u++) {
        delta = max(delta, static_cast<int>(G.neighbors(u).size()));
    }
    int k = delta + 1;
    vector<vector<int>> at(n + 1, vector<int>(k + 1, -1));
    vector<int> ec(m, 0);
    auto setColor = [&](int id, int c) {
        auto [u, v, w] = G.edge(id);
        if (ec[id] != 0) {
            at[u][ec[id]] = at[v][ec[id]] = -1;
        }
        ec[id] = c;
        if (c != 0) {
            if (at[u][c] != -1 || at[v][c] != -1) {
                throw logic_error("invalid edge recoloring");
            }
            at[u][c] = at[v][c] = id;
        }
    };
    auto other = [&](int id, int u) {
        const auto& e = G.edge(id);
        return e.u == u ? e.v : e.u;
    };
    auto missing = [&](int u) {
        for (int c = 1; c <= k; c++) {
            if (at[u][c] == -1) {
                return c;
            }
        }
        throw logic_error("no missing color");
    };

    for (int id = 0; id < m; id++) {
        auto [u, v, w] = G.edge(id);
        vector<int> fan{v}, F{id};
        vector<bool> inFan(n + 1, false);
        inFan[v] = true;
        while (true) {
            int last = fan.back(), next = -1, eid = -1;
            for (auto [x, e] : G.neighbors(u)) {
                if (!inFan[x] && ec[e] != 0 && at[last][ec[e]] == -1) {
                    next = x;
                    eid = e;
                    break;
                }
            }
            if (next == -1) {
                break;
            }
            inFan[next] = true;
            fan.push_back(next);
            F.push_back(eid);
        }
        int c = missing(u), d = missing(fan.back());
        size_t end = fan.size() - 1;
        if (at[u][d] != -1) {
            size_t p = 1;
            while (p < F.size() && ec[F[p]] != d) {
                p++;
            }
            if (p == F.size()) {
                throw logic_error("fan is not maximal");
            }
            vector<int> path, old;
            vector<bool> onPath(n + 1, false);
            int x = u, want = d;
            onPath[x] = true;
            while (at[x][want] != -1) {
                int e = at[x][want];
                path.push_back(e);
                old.push_back(want);
                x = other(e, x);
                onPath[x] = true;
                want = want == d ? c : d;
            }
            for (int e : path) {
                setColor(e, 0);
            }
            for (size_t i = 0; i < path.size(); i++) {
                setColor(path[i], old[i] == d ? c : d);
            }
            if (!onPath[fan[p - 1]]) {
                end = p - 1;
            }
        }
        vector<int> shift;
        for (size_t i = 1; i <= end; i++) {
            shift.push_back(ec[F[i]]);
        }
        for (size_t i = 0; i <= end; i++) {
            setColor(F[i], 0);
        }
        for (size_t i = 0; i < end; i++) {
            setColor(F[i], shift[i]);
        }
        setColor(F[end], d);
    }
    vector<int> remap(k + 1, 0);
    int count = 0;
    for (int& c : ec) {
        if (c == 0) {
            throw logic_error("uncolored edge");
        }
        if (remap[c] == 0) {
            remap[c] = ++count;
        }
        c = remap[c];
    }
    return {count, ec};
}
