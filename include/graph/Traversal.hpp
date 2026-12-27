#pragma once

#include "graph/Graph.hpp"

struct BFSResult {
    std::vector<int> order;
    std::vector<int> d;
    std::vector<int> parent;
};

struct BipartiteResult {
    bool bipartite;
    std::vector<int> color;
};

class Traversal {
private:
    static void DFS(const Graph& G, int u, std::vector<bool>& visited,
                    std::vector<int>& order);

public:
    std::vector<int> dfs(const Graph& G, int s) const;
    BFSResult bfs(const Graph& G, int s) const;
    std::vector<std::vector<int>> connectedComponents(const Graph& G) const;
    BipartiteResult isBipartite(const Graph& G) const;
};
