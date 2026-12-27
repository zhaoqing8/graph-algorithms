#include "graph/WeightedMatching.hpp"
#include "graph/Arithmetic.hpp"
#include <functional>
#include <stdexcept>

using namespace std;

// Exact minimum-weight perfect matching on an even complete graph;
// exponential subset DP, deliberately distinguished from weighted Blossom.
WeightedMatchingResult WeightedMatching::minimumWeightPerfectMatchingDP(const Graph& G) const {
    int n = G.size();
    if (G.isDirected() || n % 2 != 0) {
        throw invalid_argument("weighted matching DP requires an even undirected complete graph");
    }
    if (n > MAX_VERTICES) {
        throw length_error("weighted matching DP supports at most 20 vertices");
    }
    vector<vector<int>> edge(n, vector<int>(n, -1));
    for (int id = 0; id < G.edgeCount(); id++) {
        auto [u, v, w] = G.edge(id);
        if (u == v) {
            continue;
        }
        u--;
        v--;
        if (edge[u][v] == -1 || w < G.edge(edge[u][v]).w) {
            edge[u][v] = edge[v][u] = id;
        }
    }
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (edge[i][j] == -1) {
                throw invalid_argument("weighted matching DP requires a complete graph");
            }
        }
    }
    int full = (1 << n) - 1;
    vector<long long> dp(full + 1, 0);
    vector<int> choice(full + 1, -1);
    vector<bool> known(full + 1, false);
    known[0] = true;
    function<long long(int)> solve = [&](int mask) -> long long {
        if (known[mask]) {
            return dp[mask];
        }
        int i = 0;
        while (!(mask & (1 << i))) {
            i++;
        }
        int rest = mask ^ (1 << i);
        for (int j = i + 1; j < n; j++) {
            if (rest & (1 << j)) {
                long long val = graph_detail::add(G.edge(edge[i][j]).w, solve(rest ^ (1 << j)));
                if (choice[mask] == -1 || val < dp[mask]) {
                    dp[mask] = val;
                    choice[mask] = j;
                }
            }
        }
        known[mask] = true;
        return dp[mask];
    };
    WeightedMatchingResult ans{solve(full), {}, {}};
    for (int mask = full; mask != 0;) {
        int i = 0;
        while (!(mask & (1 << i))) {
            i++;
        }
        int j = choice[mask];
        ans.pairs.push_back({i + 1, j + 1});
        ans.edgeIds.push_back(edge[i][j]);
        mask ^= (1 << i) | (1 << j);
    }
    return ans;
}
