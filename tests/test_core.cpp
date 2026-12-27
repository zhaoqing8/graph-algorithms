#include "graph/Graph.hpp"
#include "graph/Traversal.hpp"
#include "graph/Connectivity.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <stdexcept>

using namespace std;

// Exhaustive simple undirected graphs, n <= 5. Compare deletion definitions.
void testCuts() {
    Traversal traversal;
    Connectivity connectivity;
    for (int n = 1; n <= 5; n++) {
        vector<pair<int, int>> E;
        for (int u = 1; u <= n; u++) {
            for (int v = u + 1; v <= n; v++) {
                E.push_back({u, v});
            }
        }
        for (int mask = 0; mask < (1 << E.size()); mask++) {
            Graph G(n);
            for (size_t i = 0; i < E.size(); i++) {
                if (mask & (1 << i)) {
                    G.addEdge(E[i].first, E[i].second);
                }
            }
            size_t count = traversal.connectedComponents(G).size();
            auto ans = connectivity.cutVerticesAndBridges(G);
            vector<int> cutVertices;
            vector<int> bridges;
            for (int s = 1; s <= n; s++) {
                Graph H(n);
                for (auto [u, v, w] : G.allEdges()) {
                    if (u != s && v != s) {
                        H.addEdge(u, v, w);
                    }
                }
                // Deleted vertex remains isolated, so subtract one.
                if (traversal.connectedComponents(H).size() - 1 > count) {
                    cutVertices.push_back(s);
                }
            }
            for (int id = 0; id < G.edgeCount(); id++) {
                Graph H(n);
                for (int i = 0; i < G.edgeCount(); i++) {
                    if (i != id) {
                        auto [u, v, w] = G.edge(i);
                        H.addEdge(u, v, w);
                    }
                }
                if (traversal.connectedComponents(H).size() > count) {
                    bridges.push_back(id);
                }
            }
            sort(ans.bridges.begin(), ans.bridges.end());
            assert(ans.cutVertices == cutVertices);
            assert(ans.bridges == bridges);
        }
    }
}

int main() {
    Graph G(5);
    int a = G.addEdge(1, 2, 8);
    int b = G.addEdge(2, 3);
    int c = G.addEdge(2, 3);
    assert(a == 0 && b == 1 && c == 2);
    assert(G.edge(a).w == 8 && G.edge(b).w == 1);
    assert(G.neighbors(2).size() == 3);
    assert(G.edgeCount() == 3);

    Traversal traversal;
    auto bfs = traversal.bfs(G, 1);
    assert((bfs.d == vector<int>{-1, 0, 1, 2, -1, -1}));
    assert((bfs.order == vector<int>{1, 2, 3}));
    assert((traversal.dfs(G, 1) == vector<int>{1, 2, 3}));
    assert(traversal.connectedComponents(G).size() == 3);
    assert(traversal.isBipartite(G).bipartite);
    assert(traversal.bfs(G, 3).d[1] == 2);

    Connectivity connectivity;
    auto cut = connectivity.cutVerticesAndBridges(G);
    assert((cut.cutVertices == vector<int>{2}));
    assert((cut.bridges == vector<int>{a}));
    G.addEdge(3, 1);
    cut = connectivity.cutVerticesAndBridges(G);
    assert(cut.cutVertices.empty() && cut.bridges.empty());
    assert(!traversal.isBipartite(G).bipartite);

    Graph loop(2);
    loop.addEdge(1, 1);
    assert(loop.neighbors(1).size() == 2);
    assert(!traversal.isBipartite(loop).bipartite);
    assert(connectivity.cutVerticesAndBridges(loop).bridges.empty());

    Graph D(3, true);
    D.addEdge(2, 1, -3);
    assert(D.neighbors(1).empty());
    assert(traversal.bfs(D, 1).d[2] == -1);
    assert(traversal.bfs(D, 2).d[1] == 1);
    bool thrown = false;
    try {
        traversal.connectedComponents(D);
    }
    catch (const invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
    thrown = false;
    try {
        G.addEdge(0, 1);
    }
    catch (const out_of_range&) {
        thrown = true;
    }
    assert(thrown);
    assert(G.edgeCount() == 4);

    Graph empty(0);
    assert(traversal.connectedComponents(empty).empty());
    assert(traversal.isBipartite(empty).bipartite);
    assert(connectivity.cutVerticesAndBridges(empty).cutVertices.empty());
    testCuts();
    cout << "Core tests passed\n";
}
