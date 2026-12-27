#include "graph/TravelingSalesman.hpp"
#include "graph/Arithmetic.hpp"
#include "graph/Euler.hpp"
#include "graph/SpanningTree.hpp"
#include "graph/WeightedMatching.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>

using namespace std;

vector<vector<long long>> TravelingSalesman::metric(const Graph& G) {
    if (G.isDirected()) {
        throw invalid_argument("metric TSP requires an undirected graph");
    }
    int n = G.size();
    vector<vector<long long>> d(n + 1, vector<long long>(n + 1, -1));
    for (int u = 1; u <= n; u++) {
        d[u][u] = 0;
    }
    for (auto [u, v, w] : G.allEdges()) {
        if (u == v || w < 0 || d[u][v] != -1) {
            throw invalid_argument("metric TSP requires a simple nonnegative complete graph");
        }
        d[u][v] = d[v][u] = w;
    }
    for (int u = 1; u <= n; u++) {
        for (int v = 1; v <= n; v++) {
            if (d[u][v] == -1) {
                throw invalid_argument("metric TSP requires a complete graph");
            }
        }
    }
    for (int u = 1; u <= n; u++) {
        for (int v = 1; v <= n; v++) {
            for (int k = 1; k <= n; k++) {
                if (d[u][k] <= numeric_limits<long long>::max() - d[k][v] &&
                    d[u][v] > d[u][k] + d[k][v]) {
                    throw invalid_argument("TSP weights violate the triangle inequality");
                }
            }
        }
    }
    return d;
}

// CH 6.5, nearest-neighbor construction for metric TSP.
TourResult TravelingSalesman::nearestNeighbor(const Graph& G, int s) const {
    auto d = metric(G);
    int n = G.size();
    if (n == 0) {
        return {0, {}};
    }
    G.checkVertex(s);
    vector<bool> visited(n + 1, false);
    TourResult ans{0, {s}};
    visited[s] = true;
    int u = s;
    for (int i = 1; i < n; i++) {
        int v = 0;
        for (int x = 1; x <= n; x++) {
            if (!visited[x] && (v == 0 || d[u][x] < d[u][v])) {
                v = x;
            }
        }
        ans.cost = graph_detail::add(ans.cost, d[u][v]);
        ans.vertices.push_back(v);
        visited[v] = true;
        u = v;
    }
    ans.cost = graph_detail::add(ans.cost, d[u][s]);
    ans.vertices.push_back(s);
    return ans;
}

// Christofides-Serdyukov: MST, exact minimum-weight odd-vertex matching,
// Euler circuit, metric shortcut. The matching DP imposes a 20-odd limit.
TourResult TravelingSalesman::christofides(const Graph& G, int s) const {
    auto d = metric(G);
    int n = G.size();
    if (n == 0) {
        return {0, {}};
    }
    G.checkVertex(s);
    if (n == 1) {
        return {0, {s, s}};
    }
    Graph H(n);
    for (int id : SpanningTree().kruskal(G).edgeIds) {
        auto [u, v, w] = G.edge(id);
        H.addEdge(u, v, w);
    }
    vector<int> odd;
    for (int u = 1; u <= n; u++) {
        if (H.neighbors(u).size() % 2 != 0) {
            odd.push_back(u);
        }
    }
    int k = static_cast<int>(odd.size());
    if (k > WeightedMatching::MAX_VERTICES) {
        throw length_error("Christofides matching DP supports at most 20 odd vertices");
    }
    Graph K(k);
    for (int i = 0; i < k; i++) {
        for (int j = i + 1; j < k; j++) {
            K.addEdge(i + 1, j + 1, d[odd[i]][odd[j]]);
        }
    }
    auto matching = WeightedMatching().minimumWeightPerfectMatchingDP(K);
    for (auto [i, j] : matching.pairs) {
        H.addEdge(odd[i - 1], odd[j - 1], d[odd[i - 1]][odd[j - 1]]);
    }
    auto circuit = Euler().hierholzer(H);
    if (!circuit.exists) {
        throw logic_error("Christofides augmented graph is not Eulerian");
    }
    vector<bool> visited(n + 1, false);
    vector<int> tour;
    for (int u : circuit.vertices) {
        if (!visited[u]) {
            visited[u] = true;
            tour.push_back(u);
        }
    }
    auto pos = find(tour.begin(), tour.end(), s);
    rotate(tour.begin(), pos, tour.end());
    tour.push_back(s);
    long long cost = 0;
    for (size_t i = 1; i < tour.size(); i++) {
        cost = graph_detail::add(cost, d[tour[i - 1]][tour[i]]);
    }
    return {cost, tour};
}
