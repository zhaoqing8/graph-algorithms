#include "graph/IndependentCoverDominating.hpp"
#include <algorithm>
#include <stdexcept>

using namespace std;

namespace {
void check(const Graph& G) {
    if (G.isDirected()) {
        throw invalid_argument("requires an undirected graph");
    }
    for (const auto& e : G.allEdges()) {
        if (e.u == e.v) {
            throw invalid_argument("requires a loopless graph");
        }
    }
}
}

// CH 8.2: maximal matching, also a 2-approximation for edge domination.
vector<int> IndependentCoverDominating::maximalEdgeIndependentSet(const Graph& G) const {
    check(G);
    vector<bool> saturated(G.size() + 1, false);
    vector<int> ans;
    for (int id = 0; id < G.edgeCount(); id++) {
        auto [u, v, w] = G.edge(id);
        if (!saturated[u] && !saturated[v]) {
            ans.push_back(id);
            saturated[u] = saturated[v] = true;
        }
    }
    return ans;
}

vector<int> IndependentCoverDominating::approximateEdgeDominatingSet(const Graph& G) const {
    return maximalEdgeIndependentSet(G);
}

// CH 8.3 and 8.5: choose minimum / maximum degree in the remaining induced graph.
vector<int> IndependentCoverDominating::degreeGreedy(const Graph& G, bool minimum) {
    check(G);
    int n = G.size();
    vector<bool> active(n + 1, true);
    vector<int> d(n + 1, 0), ans;
    for (int u = 1; u <= n; u++) {
        d[u] = static_cast<int>(G.neighbors(u).size());
    }
    int remaining = n;
    auto remove = [&](int u) {
        if (!active[u]) {
            return;
        }
        active[u] = false;
        remaining--;
        for (auto [v, id] : G.neighbors(u)) {
            if (active[v]) {
                d[v]--;
            }
        }
    };
    while (remaining > 0) {
        int s = 0;
        for (int u = 1; u <= n; u++) {
            if (active[u] && (s == 0 || (minimum ? d[u] < d[s] : d[u] > d[s]))) {
                s = u;
            }
        }
        ans.push_back(s);
        remove(s);
        for (auto [v, id] : G.neighbors(s)) {
            remove(v);
        }
    }
    return ans;
}

vector<int> IndependentCoverDominating::approximateVertexIndependentSet(const Graph& G) const {
    return degreeGreedy(G, true);
}

// CH 8.4: endpoints of a maximal matching.
vector<int> IndependentCoverDominating::approximateVertexCover(const Graph& G) const {
    vector<int> ans;
    for (int id : maximalEdgeIndependentSet(G)) {
        ans.push_back(G.edge(id).u);
        ans.push_back(G.edge(id).v);
    }
    return ans;
}

vector<int> IndependentCoverDominating::approximateVertexDominatingSet(const Graph& G) const {
    return degreeGreedy(G, false);
}

// Standard greedy set cover variant. Unlike CH 8.5, a covered vertex
// remains eligible if its closed neighborhood covers uncovered vertices.
vector<int> IndependentCoverDominating::setCoverDominatingSet(const Graph& G) const {
    check(G);
    int n = G.size();
    vector<vector<int>> closed(n + 1);
    for (int u = 1; u <= n; u++) {
        closed[u].push_back(u);
        for (auto [v, id] : G.neighbors(u)) {
            closed[u].push_back(v);
        }
        sort(closed[u].begin(), closed[u].end());
        closed[u].erase(unique(closed[u].begin(), closed[u].end()), closed[u].end());
    }
    vector<bool> covered(n + 1, false);
    vector<int> ans;
    int count = 0;
    while (count < n) {
        int s = 0, best = 0;
        for (int u = 1; u <= n; u++) {
            int gain = 0;
            for (int v : closed[u]) {
                if (!covered[v]) {
                    gain++;
                }
            }
            if (gain > best) {
                s = u;
                best = gain;
            }
        }
        ans.push_back(s);
        for (int v : closed[s]) {
            if (!covered[v]) {
                covered[v] = true;
                count++;
            }
        }
    }
    return ans;
}
