#include "graph/Graph.hpp"

#include <limits>
#include <stdexcept>

using namespace std;

Graph::Graph(int n, bool directed) {
    if (n < 0) {
        throw invalid_argument("negative vertex count");
    }
    this->n = n;
    this->directed = directed;
    adj.resize(static_cast<size_t>(n) + 1);
}

void Graph::checkVertex(int u) const {
    if (u < 1 || u > n) {
        throw out_of_range("invalid vertex");
    }
}

int Graph::addEdge(int u, int v, long long w) {
    checkVertex(u);
    checkVertex(v);
    if (edges.size() >= static_cast<size_t>(numeric_limits<int>::max())) {
        throw length_error("too many edges");
    }
    int id = static_cast<int>(edges.size());
    edges.push_back({u, v, w});
    adj[u].push_back({v, id});
    if (!directed) {
        adj[v].push_back({u, id});
    }
    return id;
}

int Graph::size() const {
    return n;
}

int Graph::edgeCount() const {
    return static_cast<int>(edges.size());
}

bool Graph::isDirected() const {
    return directed;
}

const vector<AdjEdge>& Graph::neighbors(int u) const {
    checkVertex(u);
    return adj[u];
}

const Edge& Graph::edge(int id) const {
    if (id < 0 || id >= edgeCount()) {
        throw out_of_range("invalid edge ID");
    }
    return edges[id];
}

const vector<Edge>& Graph::allEdges() const {
    return edges;
}
