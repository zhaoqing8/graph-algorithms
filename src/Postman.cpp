#include "graph/Postman.hpp"
#include "graph/Arithmetic.hpp"
#include "graph/Euler.hpp"
#include "graph/ShortestPaths.hpp"
#include "graph/WeightedMatching.hpp"
#include <stdexcept>

using namespace std;

PostmanResult Postman::chinesePostman(const Graph& G) const {
    if (G.isDirected()) {
        throw invalid_argument("Chinese postman currently requires an undirected graph");
    }
    int n = G.size();
    long long total = 0;
    for (const auto& e : G.allEdges()) {
        if (e.w < 0 || e.w == ShortestPaths::INF) {
            throw invalid_argument("Chinese postman requires finite nonnegative weights");
        }
        total = graph_detail::add(total, e.w);
    }
    vector<int> odd;
    int s = 0;
    for (int u = 1; u <= n; u++) {
        if (!G.neighbors(u).empty() && s == 0) {
            s = u;
        }
        if (G.neighbors(u).size() % 2 == 1) {
            odd.push_back(u);
        }
    }
    if (s != 0) {
        auto d = ShortestPaths().dijkstra(G, s).d;
        for (int u = 1; u <= n; u++) {
            if (!G.neighbors(u).empty() && d[u] == ShortestPaths::INF) {
                return {false, 0, {}, {}, {}};
            }
        }
    }
    int k = static_cast<int>(odd.size());
    if (k > MAX_ODD_VERTICES) {
        throw length_error("exact subset DP supports at most 20 odd vertices");
    }
    vector<PathResult> paths;
    for (int u : odd) {
        paths.push_back(ShortestPaths().dijkstra(G, u));
    }
    Graph K(k);
    for (int i = 0; i < k; i++) {
        for (int j = i + 1; j < k; j++) {
            K.addEdge(i + 1, j + 1, paths[i].d[odd[j]]);
        }
    }
    auto matching = WeightedMatching().minimumWeightPerfectMatchingDP(K);
    total = graph_detail::add(total, matching.weight);

    Graph H = G;
    vector<int> original;
    for (int id = 0; id < G.edgeCount(); id++) {
        original.push_back(id);
    }
    vector<pair<int, int>> pairs;
    for (auto [x, y] : matching.pairs) {
        int i = x - 1, j = y - 1;
        pairs.push_back({odd[i], odd[j]});
        int v = odd[j];
        while (v != odd[i]) {
            int u = paths[i].parent[v];
            int chosen = -1;
            for (auto [x, id] : G.neighbors(u)) {
                if (x == v && graph_detail::distanceAdd(paths[i].d[u], G.edge(id).w) == paths[i].d[v]) {
                    chosen = id;
                    break;
                }
            }
            if (chosen == -1) {
                throw logic_error("cannot reconstruct shortest path");
            }
            H.addEdge(u, v, G.edge(chosen).w);
            original.push_back(chosen);
            v = u;
        }
    }
    auto trail = Euler().hierholzer(H);
    if (!trail.exists) {
        throw logic_error("augmented graph is not Eulerian");
    }
    for (int& id : trail.edgeIds) {
        id = original[id];
    }
    return {true, total, trail.vertices, trail.edgeIds, pairs};
}
