#pragma once

#include "graph/Graph.hpp"

struct CutResult {
    std::vector<int> cutVertices;
    std::vector<int> bridges;
};

struct OrientationResult {
    bool exists;
    std::vector<Edge> arcs;
};

class Connectivity {
private:
    static void DFSCV(const Graph& G, int u, int parentEdge, int& timer,
                      std::vector<int>& dfn, std::vector<int>& low,
                      std::vector<bool>& iscut, std::vector<int>& bridges);

    static void DFSBlk(const Graph& G, int u, int parentEdge, int& timer,
                       std::vector<int>& dfn, std::vector<int>& low,
                       std::vector<int>& st, std::vector<std::vector<int>>& bcc);
    static void DFSSCC(const Graph& G, int u, int& timer,
                       std::vector<int>& d, std::vector<int>& low,
                       std::vector<int>& S, std::vector<bool>& inS,
                       std::vector<std::vector<int>>& scc);

public:
    CutResult cutVerticesAndBridges(const Graph& G) const;
    std::vector<std::vector<int>> blocks(const Graph& G) const;
    std::vector<std::vector<int>> tarjan(const Graph& G) const;
    std::vector<std::vector<int>> weaklyConnectedComponents(const Graph& G) const;
    OrientationResult strongOrientation(const Graph& G) const;
    int edgeConnectivity(const Graph& G) const;
    int vertexConnectivity(const Graph& G) const;
};
