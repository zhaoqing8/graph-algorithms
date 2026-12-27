#pragma once
#include "graph/Graph.hpp"
#include <cstddef>

struct MatchingResult {
    int count;
    std::vector<int> match;
    std::vector<int> edgeIds;
};

struct EdgeCoverResult {
    bool exists;
    std::vector<int> edgeIds;
};

class Matching {
private:
    static bool DFSAP(const Graph& G, int u, std::vector<bool>& visited,
                      std::vector<int>& match);
    static bool HKBFS(const Graph& G, const std::vector<int>& color,
                      const std::vector<int>& match, std::vector<int>& d, int& D);
    static bool HKDFS(const Graph& G, int u, std::vector<int>& match,
                      std::vector<int>& d, int D, std::vector<std::size_t>& pos);
    static int lca(int n, int u, int v, const std::vector<int>& match,
                   const std::vector<int>& parent, const std::vector<int>& base);
    static void markPath(int B, int u, int v, const std::vector<int>& match,
                         std::vector<int>& parent, const std::vector<int>& base,
                         std::vector<bool>& blossom);
    static int findPath(int n, int x, const std::vector<std::vector<int>>& adj,
                        const std::vector<int>& match, std::vector<int>& parent);
    static void augment(int x, std::vector<int>& match,
                        const std::vector<int>& parent);
    static MatchingResult makeResult(const Graph& G, const std::vector<int>& match);

public:
    MatchingResult hungarian(const Graph& G) const;
    MatchingResult hopcroftKarp(const Graph& G) const;
    MatchingResult blossom(const Graph& G) const;
    EdgeCoverResult minimumEdgeCover(const Graph& G) const;
};
