#include "graph/Planarity.hpp"
#include "graph/Connectivity.hpp"
#include <algorithm>
#include <functional>
#include <queue>
#include <set>
#include <stdexcept>

using namespace std;

namespace {
struct Fragment {
    vector<int> attachments;
    int component;
    int chord;
};

vector<int> boundaryPath(const vector<int>& face, size_t a, size_t b) {
    vector<int> ans;
    for (size_t i = a;; i = (i + 1) % face.size()) {
        ans.push_back(face[i]);
        if (i == b) {
            break;
        }
    }
    return ans;
}
}

// CH 10.1: the DMP algorithm on a simple 2-connected graph.
// Maintain an embedded subgraph and facial cycles; insert an ear of a
// fragment with the fewest admissible faces (a unique face has priority).
bool Planarity::DMPBlock(const Graph& G) {
    int n = G.size(), m = G.edgeCount();
    if (n <= 2) {
        return true;
    }
    if (static_cast<long long>(m) > 3LL * n - 6) {
        return false;
    }
    vector<int> d(n + 1, 0), parent(n + 1, 0), pe(n + 1, -1);
    vector<int> cycle, cycleEdges;
    int timer = 0;
    function<bool(int)> findCycle = [&](int u) {
        d[u] = ++timer;
        for (auto [v, id] : G.neighbors(u)) {
            if (id == pe[u]) {
                continue;
            }
            if (d[v] == 0) {
                parent[v] = u;
                pe[v] = id;
                if (findCycle(v)) {
                    return true;
                }
            }
            else if (d[v] < d[u]) {
                cycle.push_back(u);
                cycleEdges.push_back(id);
                for (int x = u; x != v;) {
                    cycleEdges.push_back(pe[x]);
                    x = parent[x];
                    cycle.push_back(x);
                }
                return true;
            }
        }
        return false;
    };
    if (!findCycle(1)) {
        throw logic_error("DMP block contains no cycle");
    }
    vector<bool> embedded(n + 1, false), used(m, false);
    for (int u : cycle) {
        embedded[u] = true;
    }
    for (int id : cycleEdges) {
        used[id] = true;
    }
    int count = static_cast<int>(cycleEdges.size());
    vector<vector<int>> faces{cycle};
    reverse(cycle.begin(), cycle.end());
    faces.push_back(cycle);

    while (count < m) {
        vector<Fragment> fragments;
        vector<int> component(n + 1, -1);
        for (int id = 0; id < m; id++) {
            auto [u, v, w] = G.edge(id);
            if (!used[id] && embedded[u] && embedded[v]) {
                fragments.push_back({{u, v}, -1, id});
            }
        }
        int c = 0;
        for (int s = 1; s <= n; s++) {
            if (embedded[s] || component[s] != -1) {
                continue;
            }
            vector<int> st{s}, attachments;
            vector<bool> attached(n + 1, false);
            component[s] = c;
            while (!st.empty()) {
                int u = st.back();
                st.pop_back();
                for (auto [v, id] : G.neighbors(u)) {
                    if (embedded[v]) {
                        if (!attached[v]) {
                            attached[v] = true;
                            attachments.push_back(v);
                        }
                    }
                    else if (component[v] == -1) {
                        component[v] = c;
                        st.push_back(v);
                    }
                }
            }
            fragments.push_back({attachments, c, -1});
            c++;
        }
        vector<vector<bool>> onFace(faces.size(), vector<bool>(n + 1, false));
        for (size_t i = 0; i < faces.size(); i++) {
            for (int u : faces[i]) {
                onFace[i][u] = true;
            }
        }
        int chosen = -1, faceId = -1;
        size_t best = faces.size() + 1;
        for (size_t i = 0; i < fragments.size(); i++) {
            const auto& B = fragments[i];
            if (B.attachments.size() < 2) {
                throw logic_error("fragment of a 2-connected block has < 2 attachments");
            }
            size_t admissible = 0;
            int first = -1;
            for (size_t f = 0; f < faces.size(); f++) {
                bool ok = true;
                for (int u : B.attachments) {
                    if (!onFace[f][u]) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    admissible++;
                    if (first == -1) {
                        first = static_cast<int>(f);
                    }
                }
            }
            if (admissible == 0) {
                return false;
            }
            if (admissible < best) {
                best = admissible;
                chosen = static_cast<int>(i);
                faceId = first;
            }
        }
        if (chosen == -1) {
            throw logic_error("missing DMP fragment");
        }

        const auto& B = fragments[chosen];
        vector<int> P, E;
        if (B.chord != -1) {
            P = B.attachments;
            E.push_back(B.chord);
        }
        else {
            int a = B.attachments.front(), b = 0;
            vector<int> prev(n + 1, 0), eid(n + 1, -1);
            queue<int> Q;
            prev[a] = a;
            Q.push(a);
            while (!Q.empty() && b == 0) {
                int u = Q.front();
                Q.pop();
                for (auto [v, id] : G.neighbors(u)) {
                    if (prev[v] != 0) {
                        continue;
                    }
                    if (embedded[v]) {
                        if (u != a) {
                            prev[v] = u;
                            eid[v] = id;
                            b = v;
                            break;
                        }
                    }
                    else if (component[v] == B.component) {
                        prev[v] = u;
                        eid[v] = id;
                        Q.push(v);
                    }
                }
            }
            if (b == 0) {
                throw logic_error("fragment contains no ear");
            }
            for (int x = b; x != a; x = prev[x]) {
                P.push_back(x);
                E.push_back(eid[x]);
            }
            P.push_back(a);
            reverse(P.begin(), P.end());
        }

        // Split one facial cycle into two by the new path P.
        const auto& face = faces[faceId];
        size_t a = find(face.begin(), face.end(), P.front()) - face.begin();
        size_t b = find(face.begin(), face.end(), P.back()) - face.begin();
        if (a == face.size() || b == face.size() || a == b) {
            throw logic_error("ear endpoints are not distinct on the selected face");
        }
        auto f1 = boundaryPath(face, a, b);
        auto f2 = boundaryPath(face, b, a);
        for (size_t i = P.size() - 1; i > 1; i--) {
            f1.push_back(P[i - 1]);
        }
        for (size_t i = 1; i + 1 < P.size(); i++) {
            f2.push_back(P[i]);
        }
        faces[faceId] = std::move(f1);
        faces.push_back(std::move(f2));
        for (int u : P) {
            embedded[u] = true;
        }
        for (int id : E) {
            if (used[id]) {
                throw logic_error("DMP attempted to re-embed an edge");
            }
            used[id] = true;
            count++;
        }
    }
    return true;
}

bool Planarity::dmp(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("DMP requires an undirected graph");
    }
    // Loops and parallel edges do not change planarity. Project to a
    // simple graph before running the textbook block algorithm.
    Graph H(G.size());
    set<pair<int, int>> seen;
    for (auto [u, v, w] : G.allEdges()) {
        if (u != v && seen.insert(minmax(u, v)).second) {
            H.addEdge(u, v);
        }
    }
    auto blocks = Connectivity().blocks(H);
    vector<int> local(H.size() + 1, 0);
    for (const auto& B : blocks) {
        if (B.size() <= 2) {
            continue;
        }
        Graph J(static_cast<int>(B.size()));
        for (size_t i = 0; i < B.size(); i++) {
            local[B[i]] = static_cast<int>(i + 1);
        }
        for (int u : B) {
            for (auto [v, id] : H.neighbors(u)) {
                if (u < v && local[v] != 0) {
                    J.addEdge(local[u], local[v]);
                }
            }
        }
        if (!DMPBlock(J)) {
            return false;
        }
        for (int u : B) {
            local[u] = 0;
        }
    }
    return true;
}
