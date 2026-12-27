#include "graph/Coloring.hpp"
#include "graph/Connectivity.hpp"
#include "graph/Euler.hpp"
#include "graph/Graph.hpp"
#include "graph/GraphOperations.hpp"
#include "graph/GraphPair.hpp"
#include "graph/IndependentCoverDominating.hpp"
#include "graph/Matching.hpp"
#include "graph/MaxFlow.hpp"
#include "graph/Planarity.hpp"
#include "graph/Postman.hpp"
#include "graph/ShortestPaths.hpp"
#include "graph/SpanningTree.hpp"
#include "graph/TravelingSalesman.hpp"
#include "graph/Traversal.hpp"
#include "graph/WeightedMatching.hpp"

#include <algorithm>
#include <charconv>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

using namespace std;

namespace {

class Input {
private:
    istream& in;
public:
    explicit Input(istream& in) : in(in) {
    }
    string word(const char* field) {
        string token;
        if (!(in >> token)) {
            throw invalid_argument(string("missing ") + field);
        }
        return token;
    }
    template<class T>
    T number(const char* field) {
        string token = word(field);
        T value;
        auto result = from_chars(token.data(), token.data() + token.size(), value);
        if (result.ec != errc() || result.ptr != token.data() + token.size()) {
            throw invalid_argument(string("invalid integer for ") + field);
        }
        return value;
    }
    int count(const char* field) {
        int value = number<int>(field);
        if (value < 0) {
            throw invalid_argument(string("negative ") + field);
        }
        return value;
    }
    void finish() {
        string token;
        if (in >> token) {
            throw invalid_argument("unexpected trailing input");
        }
        if (in.bad()) {
            throw runtime_error("input stream failure");
        }
    }
};

template<class T>
void line(ostream& out, const vector<T>& V, size_t first = 0) {
    for (size_t i = first; i < V.size(); i++) {
        if (i != first) {
            out << ' ';
        }
        out << V[i];
    }
    out << '\n';
}

template<class T>
void counted(ostream& out, const vector<T>& V) {
    out << V.size();
    for (const auto& v : V) {
        out << ' ' << v;
    }
    out << '\n';
}

void setLine(ostream& out, vector<int> V) {
    sort(V.begin(), V.end());
    counted(out, V);
}

void distanceLine(ostream& out, const vector<long long>& d) {
    for (size_t i = 1; i < d.size(); i++) {
        if (i != 1) {
            out << ' ';
        }
        if (d[i] == ShortestPaths::INF) {
            out << "INF";
        }
        else {
            out << d[i];
        }
    }
    out << '\n';
}

void components(ostream& out, vector<vector<int>> C) {
    for (auto& V : C) {
        sort(V.begin(), V.end());
    }
    sort(C.begin(), C.end());
    out << C.size() << '\n';
    for (const auto& V : C) {
        counted(out, V);
    }
}

void yesNo(ostream& out, bool yes) {
    out << (yes ? "YES" : "NO") << '\n';
}

void edges(ostream& out, const Graph& G) {
    out << G.size() << ' ' << G.edgeCount() << '\n';
    for (auto [u, v, w] : G.allEdges()) {
        out << u << ' ' << v << ' ' << w << '\n';
    }
}

void path(ostream& out, const PathResult& ans) {
    if (ans.negativeCycle) {
        out << "NEGATIVE_CYCLE\n";
    }
    else {
        distanceLine(out, ans.d);
    }
}

void allPairs(ostream& out, const AllPairsResult& ans) {
    if (ans.negativeCycle) {
        out << "NEGATIVE_CYCLE\n";
        return;
    }
    for (size_t i = 1; i < ans.d.size(); i++) {
        distanceLine(out, ans.d[i]);
    }
}

void euler(ostream& out, const EulerResult& ans) {
    yesNo(out, ans.exists);
    if (ans.exists) {
        counted(out, ans.vertices);
        counted(out, ans.edgeIds);
    }
}

void matching(ostream& out, const MatchingResult& ans) {
    out << ans.count << '\n';
    line(out, ans.match, 1);
    setLine(out, ans.edgeIds);
}

void tree(ostream& out, const TreeResult& ans) {
    out << ans.weight << ' ' << ans.components << '\n';
    setLine(out, ans.edgeIds);
}

void pairs(ostream& out, const vector<pair<int, int>>& V) {
    out << V.size() << '\n';
    for (auto [u, v] : V) {
        out << u << ' ' << v << '\n';
    }
}

void coloring(ostream& out, const ColoringResult& ans, size_t first) {
    out << ans.colors << '\n';
    line(out, ans.color, first);
}

enum class Direction { Undirected, Directed, EitherU, EitherD };
enum class Shape { Graph, Source, Flow, GraphPair, DSU };

struct Command {
    string name;
    Shape shape;
    Direction direction;
    bool weighted;
    string output;
    function<void(const Graph&, int, int, ostream&)> run;
};

string directionName(Direction d) {
    if (d == Direction::Undirected) {
        return "undirected only";
    }
    if (d == Direction::Directed) {
        return "directed only";
    }
    return d == Direction::EitherU ? "either; default undirected" : "either; default directed";
}

bool defaultDirected(Direction d) {
    return d == Direction::Directed || d == Direction::EitherD;
}

string inputName(const Command& c) {
    if (c.shape == Shape::GraphPair) {
        return "n q; q operations: toggle g k followed by k pairs u v, complement g, counts, intersection-union";
    }
    if (c.shape == Shape::DSU) {
        return "n q; q operations: unite u v, same u v, find u";
    }
    string header = c.shape == Shape::Source ? "n m s" : (c.shape == Shape::Flow ? "n m s t" : "n m");
    return header + "; m rows " + (c.weighted ? "u v w" : "u v");
}

class CommandRegistry {
private:
    vector<Command> commands;

public:
    CommandRegistry() {
        using D = Direction;
        using S = Shape;
        auto add = [&](const string& name, S shape, D dir, bool weighted, const string& output,
                       function<void(const Graph&, int, int, ostream&)> run) {
            commands.push_back({name, shape, dir, weighted, output, std::move(run)});
        };
        add("adjacency-matrix", S::Graph, D::EitherU, false, "n rows, adjacency multiplicity matrix",
            [](const Graph& G, int, int, ostream& o) {
                auto A = GraphOperations().adjacencyMatrix(G);
                for (int i = 1; i <= G.size(); i++) {
                    line(o, A[i], 1);
                }
            });
        add("transpose", S::Graph, D::EitherD, true, "n m; m rows u v w",
            [](const Graph& G, int, int, ostream& o) { edges(o, GraphOperations().transpose(G)); });
        add("complement", S::Graph, D::EitherU, false, "n m; m rows u v w (unit weights)",
            [](const Graph& G, int, int, ostream& o) { edges(o, GraphOperations().complement(G)); });
        add("has-cycle", S::Graph, D::EitherU, false, "YES or NO",
            [](const Graph& G, int, int, ostream& o) { yesNo(o, GraphOperations().hasCycle(G)); });
        add("dfs", S::Source, D::EitherU, false, "count followed by DFS visit order",
            [](const Graph& G, int s, int, ostream& o) { counted(o, Traversal().dfs(G, s)); });
        add("bfs", S::Source, D::EitherU, false, "distances; counted order; parents",
            [](const Graph& G, int s, int, ostream& o) {
                auto ans = Traversal().bfs(G, s);
                line(o, ans.d, 1);
                counted(o, ans.order);
                line(o, ans.parent, 1);
            });
        add("connected-components", S::Graph, D::Undirected, false, "component count; counted sorted vertices per component",
            [](const Graph& G, int, int, ostream& o) { components(o, Traversal().connectedComponents(G)); });
        add("bipartite", S::Graph, D::Undirected, false, "YES then vertex colors 0/1; or NO",
            [](const Graph& G, int, int, ostream& o) {
                auto ans = Traversal().isBipartite(G);
                yesNo(o, ans.bipartite);
                if (ans.bipartite) {
                    line(o, ans.color, 1);
                }
            });
        add("cut-vertices", S::Graph, D::Undirected, false, "counted sorted articulation vertices",
            [](const Graph& G, int, int, ostream& o) { setLine(o, Connectivity().cutVerticesAndBridges(G).cutVertices); });
        add("bridges", S::Graph, D::Undirected, false, "counted sorted bridge edge IDs",
            [](const Graph& G, int, int, ostream& o) { setLine(o, Connectivity().cutVerticesAndBridges(G).bridges); });
        add("cut-vertices-bridges", S::Graph, D::Undirected, false, "counted cut vertices; counted bridge IDs",
            [](const Graph& G, int, int, ostream& o) {
                auto ans = Connectivity().cutVerticesAndBridges(G);
                setLine(o, ans.cutVertices);
                setLine(o, ans.bridges);
            });
        add("blocks", S::Graph, D::Undirected, false, "block count; counted sorted vertices per block",
            [](const Graph& G, int, int, ostream& o) { components(o, Connectivity().blocks(G)); });
        add("tarjan", S::Graph, D::Directed, false, "SCC count; counted sorted vertices per SCC",
            [](const Graph& G, int, int, ostream& o) { components(o, Connectivity().tarjan(G)); });
        add("weak-components", S::Graph, D::EitherD, false, "component count; counted sorted vertices per component",
            [](const Graph& G, int, int, ostream& o) { components(o, Connectivity().weaklyConnectedComponents(G)); });
        add("strong-orientation", S::Graph, D::Undirected, false, "YES then m rows u v in original edge ID order; or NO",
            [](const Graph& G, int, int, ostream& o) {
                auto ans = Connectivity().strongOrientation(G);
                yesNo(o, ans.exists);
                if (ans.exists) {
                    for (const auto& a : ans.arcs) {
                        o << a.u << ' ' << a.v << '\n';
                    }
                }
            });
        add("edge-connectivity", S::Graph, D::Undirected, false, "edge connectivity",
            [](const Graph& G, int, int, ostream& o) { o << Connectivity().edgeConnectivity(G) << '\n'; });
        add("vertex-connectivity", S::Graph, D::Undirected, false, "vertex connectivity",
            [](const Graph& G, int, int, ostream& o) { o << Connectivity().vertexConnectivity(G) << '\n'; });
        add("fleury", S::Graph, D::Undirected, false, "YES; counted vertices; counted edge IDs; or NO",
            [](const Graph& G, int, int, ostream& o) { euler(o, Euler().fleury(G)); });
        add("hierholzer", S::Graph, D::EitherU, false, "YES; counted vertices; counted edge IDs; or NO",
            [](const Graph& G, int, int, ostream& o) { euler(o, Euler().hierholzer(G)); });
        add("dijkstra", S::Source, D::EitherU, true, "n distances, INF for unreachable",
            [](const Graph& G, int s, int, ostream& o) { path(o, ShortestPaths().dijkstra(G, s)); });
        add("bellman-ford", S::Source, D::EitherD, true, "n distances or NEGATIVE_CYCLE",
            [](const Graph& G, int s, int, ostream& o) { path(o, ShortestPaths().bellmanFord(G, s)); });
        add("topological-sort", S::Graph, D::Directed, false, "YES then counted topological order; or NO for cycle",
            [](const Graph& G, int, int, ostream& o) {
                if (GraphOperations().hasCycle(G)) {
                    yesNo(o, false);
                }
                else {
                    yesNo(o, true);
                    counted(o, ShortestPaths().topologicalOrder(G));
                }
            });
        add("dag-shortest-paths", S::Source, D::Directed, true, "n distances",
            [](const Graph& G, int s, int, ostream& o) { path(o, ShortestPaths().dagShortestPaths(G, s)); });
        add("floyd-warshall", S::Graph, D::EitherD, true, "n rows of n distances, or NEGATIVE_CYCLE",
            [](const Graph& G, int, int, ostream& o) { allPairs(o, ShortestPaths().floydWarshall(G)); });
        add("johnson", S::Graph, D::EitherD, true, "n rows of n distances, or NEGATIVE_CYCLE",
            [](const Graph& G, int, int, ostream& o) { allPairs(o, ShortestPaths().johnson(G)); });
        add("repeated-squaring", S::Graph, D::EitherD, true, "n rows of n distances, or NEGATIVE_CYCLE",
            [](const Graph& G, int, int, ostream& o) { allPairs(o, ShortestPaths().repeatedSquaring(G)); });
        add("bottleneck", S::Graph, D::EitherU, true, "n rows of n bottleneck distances",
            [](const Graph& G, int, int, ostream& o) { allPairs(o, {false, ShortestPaths().bottleneck(G)}); });
        add("transitive-closure", S::Graph, D::EitherD, false, "n rows of n reachability flags 0/1",
            [](const Graph& G, int, int, ostream& o) {
                auto r = ShortestPaths().transitiveClosure(G);
                for (int i = 1; i <= G.size(); i++) {
                    line(o, r[i], 1);
                }
            });
        add("prim", S::Graph, D::Undirected, true, "weight components; counted forest edge IDs",
            [](const Graph& G, int, int, ostream& o) { tree(o, SpanningTree().prim(G)); });
        add("kruskal", S::Graph, D::Undirected, true, "weight components; counted forest edge IDs",
            [](const Graph& G, int, int, ostream& o) { tree(o, SpanningTree().kruskal(G)); });
        add("hungarian", S::Graph, D::Undirected, false, "matching size; n partners; counted edge IDs",
            [](const Graph& G, int, int, ostream& o) { matching(o, Matching().hungarian(G)); });
        add("hopcroft-karp", S::Graph, D::Undirected, false, "matching size; n partners; counted edge IDs",
            [](const Graph& G, int, int, ostream& o) { matching(o, Matching().hopcroftKarp(G)); });
        add("blossom", S::Graph, D::Undirected, false, "matching size; n partners; counted edge IDs",
            [](const Graph& G, int, int, ostream& o) { matching(o, Matching().blossom(G)); });
        add("minimum-edge-cover", S::Graph, D::Undirected, false, "YES then counted edge IDs; or NO",
            [](const Graph& G, int, int, ostream& o) {
                auto ans = Matching().minimumEdgeCover(G);
                yesNo(o, ans.exists);
                if (ans.exists) {
                    setLine(o, ans.edgeIds);
                }
            });
        add("weighted-matching-dp", S::Graph, D::Undirected, true, "weight; pair count and pair rows; counted edge IDs",
            [](const Graph& G, int, int, ostream& o) {
                auto ans = WeightedMatching().minimumWeightPerfectMatchingDP(G);
                o << ans.weight << '\n';
                pairs(o, ans.pairs);
                setLine(o, ans.edgeIds);
            });
        auto flow = [](const Graph& G, int s, int t, ostream& o, bool bfs) {
            FlowNetwork N(G.size());
            for (auto [u, v, w] : G.allEdges()) {
                N.addArc(u, v, w);
            }
            auto ans = bfs ? MaxFlow().edmondsKarp(N, s, t) : MaxFlow().fordFulkerson(N, s, t);
            o << ans.value << '\n';
            line(o, ans.flow);
            vector<int> side;
            for (int u = 1; u <= G.size(); u++) {
                if (ans.sourceSide[u]) {
                    side.push_back(u);
                }
            }
            counted(o, side);
        };
        add("ford-fulkerson", S::Flow, D::Directed, true, "max flow; m arc flows; counted min-cut source side",
            [flow](const Graph& G, int s, int t, ostream& o) { flow(G, s, t, o, false); });
        add("edmonds-karp", S::Flow, D::Directed, true, "max flow; m arc flows; counted min-cut source side",
            [flow](const Graph& G, int s, int t, ostream& o) { flow(G, s, t, o, true); });
        add("maximal-edge-independent-set", S::Graph, D::Undirected, false, "counted edge IDs",
            [](const Graph& G, int, int, ostream& o) { setLine(o, IndependentCoverDominating().maximalEdgeIndependentSet(G)); });
        add("approx-edge-dominating-set", S::Graph, D::Undirected, false, "counted edge IDs",
            [](const Graph& G, int, int, ostream& o) { setLine(o, IndependentCoverDominating().approximateEdgeDominatingSet(G)); });
        add("approx-vertex-independent-set", S::Graph, D::Undirected, false, "counted vertices",
            [](const Graph& G, int, int, ostream& o) { setLine(o, IndependentCoverDominating().approximateVertexIndependentSet(G)); });
        add("approx-vertex-cover", S::Graph, D::Undirected, false, "counted vertices",
            [](const Graph& G, int, int, ostream& o) { setLine(o, IndependentCoverDominating().approximateVertexCover(G)); });
        add("approx-vertex-dominating-set", S::Graph, D::Undirected, false, "counted vertices",
            [](const Graph& G, int, int, ostream& o) { setLine(o, IndependentCoverDominating().approximateVertexDominatingSet(G)); });
        add("set-cover-dominating-set", S::Graph, D::Undirected, false, "counted vertices",
            [](const Graph& G, int, int, ostream& o) { setLine(o, IndependentCoverDominating().setCoverDominatingSet(G)); });
        add("greedy-vertex-coloring", S::Graph, D::Undirected, false, "color count; n vertex colors",
            [](const Graph& G, int, int, ostream& o) { coloring(o, Coloring().greedyVertex(G), 1); });
        add("bipartite-edge-coloring", S::Graph, D::Undirected, false, "color count; m edge colors by ID",
            [](const Graph& G, int, int, ostream& o) { coloring(o, Coloring().bipartiteEdge(G), 0); });
        add("misra-gries", S::Graph, D::Undirected, false, "color count; m edge colors by ID",
            [](const Graph& G, int, int, ostream& o) { coloring(o, Coloring().mishraGries(G), 0); });
        add("dmp", S::Graph, D::Undirected, false, "YES if planar, otherwise NO",
            [](const Graph& G, int, int, ostream& o) { yesNo(o, Planarity().dmp(G)); });
        add("chinese-postman", S::Graph, D::Undirected, true, "YES; cost; counted vertices; counted original edge IDs; pair count and pair rows; or NO",
            [](const Graph& G, int, int, ostream& o) {
                auto ans = Postman().chinesePostman(G);
                yesNo(o, ans.exists);
                if (ans.exists) {
                    o << ans.cost << '\n';
                    counted(o, ans.vertices);
                    counted(o, ans.edgeIds);
                    pairs(o, ans.pairs);
                }
            });
        add("nearest-neighbor", S::Source, D::Undirected, true, "tour cost; counted vertices including repeated start",
            [](const Graph& G, int s, int, ostream& o) {
                auto ans = TravelingSalesman().nearestNeighbor(G, s);
                o << ans.cost << '\n';
                counted(o, ans.vertices);
            });
        add("christofides", S::Source, D::Undirected, true, "tour cost; counted vertices including repeated start",
            [](const Graph& G, int s, int, ostream& o) {
                auto ans = TravelingSalesman().christofides(G, s);
                o << ans.cost << '\n';
                counted(o, ans.vertices);
            });
        add("graph-pair", S::GraphPair, D::Undirected, false, "one line per counts or intersection-union query", {});
        add("dsu", S::DSU, D::Undirected, false, "YES/NO per unite or same; root per find", {});
    }

    const Command& get(const string& name) const {
        for (const auto& c : commands) {
            if (c.name == name) {
                return c;
            }
        }
        throw invalid_argument("unknown algorithm: " + name);
    }

    void list(ostream& o) const {
        for (const auto& c : commands) {
            o << c.name << '\n';
        }
    }

    void help(ostream& o, const Command& c) const {
        o << c.name << '\n'
          << "Input: " << inputName(c) << '\n'
          << "Direction: " << directionName(c.direction) << '\n'
          << "Output: " << c.output << '\n'
          << "Example: bash scripts/run.sh " << c.name
          << " < examples/" << c.name << ".in\n";
    }
};

void graphPair(Input& input, ostream& o) {
    int n = input.count("n"), q = input.count("q");
    GraphPair G(n);
    for (int i = 0; i < q; i++) {
        string op = input.word("operation");
        if (op == "toggle") {
            int g = input.number<int>("graph_id"), k = input.count("edge count");
            vector<pair<int, int>> E;
            for (int j = 0; j < k; j++) {
                int u = input.number<int>("u"), v = input.number<int>("v");
                E.push_back({u, v});
            }
            G.toggle_edges(g, E);
        }
        else if (op == "complement") {
            G.complement(input.number<int>("graph_id"));
        }
        else if (op == "counts") {
            auto [a, b] = G.edge_counts();
            o << a << ' ' << b << '\n';
        }
        else if (op == "intersection-union") {
            auto [p, q] = G.intersection_union_edge_counts();
            o << p << ' ' << q << '\n';
        }
        else {
            throw invalid_argument("unknown graph-pair operation");
        }
    }
}

void dsu(Input& input, ostream& o) {
    int n = input.count("n"), q = input.count("q");
    DisjointSet DS(n);
    for (int i = 0; i < q; i++) {
        string op = input.word("operation");
        int u = input.number<int>("u");
        if (op == "find") {
            o << DS.find(u) << '\n';
        }
        else if (op == "unite" || op == "same") {
            int v = input.number<int>("v");
            yesNo(o, op == "unite" ? DS.unite(u, v) : DS.find(u) == DS.find(v));
        }
        else {
            throw invalid_argument("unknown dsu operation");
        }
    }
}

void usage(ostream& o) {
    o << "Usage: graph-cli --list | --help [algorithm] | algorithm [--directed|--undirected]\n"
      << "Read input from stdin. Vertices are 1-based, edge IDs 0-based.\n"
      << "Algorithm-specific help: graph-cli --help <algorithm>.\n"
      << "Complete protocol and samples: README.md and docs/cli.md.\n";
}

} // namespace

int main(int argc, char** argv) {
    try {
        CommandRegistry registry;
        if (argc < 2) {
            throw invalid_argument("missing algorithm; use --list or --help");
        }
        string name = argv[1];
        if (name == "--list" && argc == 2) {
            registry.list(cout);
            return 0;
        }
        if (name == "--help") {
            if (argc == 2) {
                usage(cout);
            }
            else if (argc == 3) {
                registry.help(cout, registry.get(argv[2]));
            }
            else {
                throw invalid_argument("unexpected arguments after --help");
            }
            return 0;
        }
        const auto& c = registry.get(name);
        if (argc == 3 && string(argv[2]) == "--help") {
            registry.help(cout, c);
            return 0;
        }
        bool directed = defaultDirected(c.direction);
        if (argc == 3) {
            string flag = argv[2];
            if (flag == "--directed") {
                directed = true;
            }
            else if (flag == "--undirected") {
                directed = false;
            }
            else {
                throw invalid_argument("unknown option: " + flag);
            }
        }
        else if (argc > 3) {
            throw invalid_argument("too many arguments");
        }
        if ((directed && c.direction == Direction::Undirected) ||
            (!directed && c.direction == Direction::Directed)) {
            throw invalid_argument("graph direction not supported by this algorithm");
        }
        if ((c.shape == Shape::GraphPair || c.shape == Shape::DSU) && argc != 2) {
            throw invalid_argument("direction flag not supported for operation sequences");
        }

        // Buffer the result until the complete input and algorithm succeed.
        Input input(cin);
        ostringstream out;
        if (c.shape == Shape::GraphPair) {
            graphPair(input, out);
            input.finish();
        }
        else if (c.shape == Shape::DSU) {
            dsu(input, out);
            input.finish();
        }
        else {
            int n = input.count("n"), m = input.count("m");
            int s = 0, t = 0;
            if (c.shape == Shape::Source || c.shape == Shape::Flow) {
                s = input.number<int>("source");
            }
            if (c.shape == Shape::Flow) {
                t = input.number<int>("sink");
            }
            Graph G(n, directed);
            if (c.shape == Shape::Source || c.shape == Shape::Flow) {
                bool emptyTour = n == 0 && s == 1 &&
                    (name == "nearest-neighbor" || name == "christofides");
                if (!emptyTour) {
                    G.checkVertex(s);
                }
            }
            if (c.shape == Shape::Flow) {
                G.checkVertex(t);
            }
            for (int i = 0; i < m; i++) {
                int u = input.number<int>("u"), v = input.number<int>("v");
                long long w = c.weighted ? input.number<long long>("weight or capacity") : 1LL;
                G.addEdge(u, v, w);
            }
            input.finish();
            c.run(G, s, t, out);
        }
        cout << out.str();
        return 0;
    }
    catch (const invalid_argument& e) {
        cerr << "ERROR: " << e.what() << '\n';
        return 2;
    }
    catch (const out_of_range& e) {
        cerr << "ERROR: " << e.what() << '\n';
        return 2;
    }
    catch (const length_error& e) {
        cerr << "ERROR: " << e.what() << '\n';
        return 2;
    }
    catch (const overflow_error& e) {
        cerr << "ERROR: " << e.what() << '\n';
        return 2;
    }
    catch (const exception& e) {
        cerr << "ERROR: " << e.what() << '\n';
        return 3;
    }
}
