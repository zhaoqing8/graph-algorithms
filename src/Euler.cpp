#include "graph/Euler.hpp"
#include <algorithm>
#include <stdexcept>

using namespace std;

// Adapted from 3.1.cpp, GraphAlgorithms::euler_trail.
EulerResult Euler::hierholzer(const Graph& G) const {
    int n = G.size();
    int m = G.edgeCount();
    if (m == 0) {
        if (n == 0) {
            return {true, {}, {}};
        }
        return {true, {1}, {}};
    }

    int s = -1;
    if (G.isDirected()) {
        vector<int> in(n + 1, 0);
        for (const auto& e : G.allEdges()) {
            in[e.v]++;
        }
        int plus = 0, minus = 0;
        for (int u = 1; u <= n; u++) {
            int diff = static_cast<int>(G.neighbors(u).size()) - in[u];
            if (diff == 1) {
                s = u;
                plus++;
            }
            else if (diff == -1) {
                minus++;
            }
            else if (diff != 0) {
                return {false, {}, {}};
            }
        }
        if (plus != minus || plus > 1) {
            return {false, {}, {}};
        }
    }
    else {
        int oddcount = 0;
        for (int u = 1; u <= n; u++) {
            if (G.neighbors(u).size() % 2 == 1) {
                s = u;
                oddcount++;
            }
        }
        if (oddcount != 0 && oddcount != 2) {
            return {false, {}, {}};
        }
    }
    if (s == -1) {
        for (int u = 1; u <= n; u++) {
            if (!G.neighbors(u).empty()) {
                s = u;
                break;
            }
        }
    }

    vector<bool> used(m, false);
    vector<size_t> pos(n + 1, 0);
    vector<int> st{s}, incoming{-1};
    EulerResult ans{true, {}, {}};
    while (!st.empty()) {
        int u = st.back();
        const auto& adj = G.neighbors(u);
        while (pos[u] < adj.size() && used[adj[pos[u]].id]) {
            pos[u]++;
        }
        if (pos[u] == adj.size()) {
            ans.vertices.push_back(u);
            if (incoming.back() != -1) {
                ans.edgeIds.push_back(incoming.back());
            }
            incoming.pop_back();
            st.pop_back();
        }
        else {
            auto [v, id] = adj[pos[u]++];
            used[id] = true;
            st.push_back(v);
            incoming.push_back(id);
        }
    }
    if (ans.edgeIds.size() != static_cast<size_t>(m)) {
        return {false, {}, {}};
    }
    reverse(ans.vertices.begin(), ans.vertices.end());
    reverse(ans.edgeIds.begin(), ans.edgeIds.end());
    return ans;
}

// CH 3.3: avoid a bridge of the remaining graph unless no alternative exists.
EulerResult Euler::fleury(const Graph& G) const {
    if (G.isDirected()) {
        throw std::invalid_argument("Fleury requires an undirected graph");
    }
    int n = G.size(), m = G.edgeCount();
    if (m == 0) {
        return hierholzer(G);
    }
    int s = -1, odd = 0;
    for (int u = 1; u <= n; u++) {
        if (G.neighbors(u).size() % 2 != 0) {
            odd++;
            s = u;
        }
    }
    if (odd != 0 && odd != 2) {
        return {false, {}, {}};
    }
    if (s == -1) {
        for (int u = 1; u <= n; u++) {
            if (!G.neighbors(u).empty()) {
                s = u;
                break;
            }
        }
    }

    vector<bool> used(m, false);
    auto isBridge = [&](int u, int v, int id) {
        if (u == v) {
            return false;
        }
        vector<bool> visited(n + 1, false);
        vector<int> st{u};
        visited[u] = true;
        while (!st.empty()) {
            int x = st.back();
            st.pop_back();
            for (auto [y, eid] : G.neighbors(x)) {
                if (!used[eid] && eid != id && !visited[y]) {
                    if (y == v) {
                        return false;
                    }
                    visited[y] = true;
                    st.push_back(y);
                }
            }
        }
        return true;
    };

    EulerResult ans{true, {s}, {}};
    int u = s;
    for (int i = 0; i < m; i++) {
        int chosen = -1, next = -1;
        for (auto [v, id] : G.neighbors(u)) {
            if (!used[id]) {
                chosen = id;
                next = v;
                if (!isBridge(u, v, id)) {
                    break;
                }
            }
        }
        if (chosen == -1) {
            return {false, {}, {}};
        }
        used[chosen] = true;
        ans.edgeIds.push_back(chosen);
        ans.vertices.push_back(next);
        u = next;
    }
    return ans;
}
