# Graph Algorithms — 问题求解（三）

**S4：期末大作业交付版（已完成 Linux 与 macOS 实机兼容性验收）。** 采用 C++17、面向对象图模型和按问题封装的算法类，提供 52 个独立命令入口、逐命令样例、自动化测试与 GitHub Actions 检查。中国邮递员与 Christofides 使用有上限的精确匹配子集 DP，不能视为任意规模的多项式加权花算法。

## 1. 快速开始（助教 / Agent）

依赖：Bash（macOS 自带 Bash 3 也可）、支持 C++17 的编译器（默认 g++）、ar、常见 POSIX 工具（diff、sort、grep 等）。**无第三方 C++ 库、Python 包或网络下载依赖。**

克隆本仓库后进入仓库根目录，执行：

```bash
bash scripts/build.sh
bash scripts/test.sh
bash scripts/run.sh --list
```

- build.sh 生成 `build/libgraph.a`（可独立链接）和 `build/graph-cli`（统一命令行程序）。
- test.sh 重新构建并运行全部 C++ 性质测试和 CLI 样例/错误用例；成功退出 0，任何失败返回非零。
- run.sh 可直接运行任意算法；未构建或相关源文件较新时自动构建，构建日志写入 stderr，不混入算法 stdout。运行与当前工作目录无关。
- 使用其他编译器：`CXX=clang++ bash scripts/build.sh` 或 `CXX=clang++ bash scripts/test.sh`，需本机安装编译器。run.sh 默认复用现有可执行文件。
- `.github/workflows/test.yml` 配置 Linux/g++ 和 macOS/clang++ 的 CI。Linux 远程测试全部通过；macOS 云端任务两次排队后被取消，未实际执行。2026-12-29 已在 MacBook 上从 GitHub 全新克隆，使用 `CXX=clang++ bash scripts/test.sh` 完成全部实机测试。详见 [验收记录](docs/verification.md) 和 [GitHub Actions](https://github.com/zhaoqing8/graph-algorithms/actions/runs/52113424180)。

### 单个算法

```bash
bash scripts/run.sh --help dijkstra
bash scripts/run.sh dijkstra < examples/dijkstra.in
diff -u examples/dijkstra.out <(bash scripts/run.sh dijkstra < examples/dijkstra.in)
```

Dijkstra 示例：默认无向赋权图，输入第一行 n m s，随后 m 行 u v w。

```text
4 4 1
1 2 2
1 3 5
2 3 1
3 4 4
```

输出：

```text
0 2 3 7
```

### 统一评测协议

- `bash scripts/run.sh --list` 每行输出一个可运行算法名称，共 52 个。
- `bash scripts/run.sh --help <algorithm>` 输出该算法的输入、默认方向、输出及样例命令；全部命令有同名 `examples/<algorithm>.in` 与 `.out`。
- 普通图输入为 n m；单源算法输入为 n m s；流为 n m s t。随后无权算法 m 行 u v，赋权/容量算法 m 行 u v w。GraphPair 和 DSU 采用单独的操作序列格式。
- 顶点从 1 编号，输入中的第 i 条边 ID 为 i-1（从 0 编号）。图方向按命令默认值；支持双向类型的算法可加 `--directed` 或 `--undirected`。数值为十进制整数，不允许额外尾随 token。
- 正常输出写 stdout，错误写 stderr；**退出 0** 表示正常得到结论（包含 NO、NEGATIVE_CYCLE）；**退出 2** 表示非法输入/参数、不适用、超出支持规模或整数溢出；**退出 3** 表示其他程序运行异常。不可达距离为 INF（BFS 为 -1），无匹配/前驱顶点为 0。
- 对多解算法，样例是当前实现的一个确定性输出；测试其他输入应验证解的性质与目标值，而不能要求与另一实现的合法序列完全相同。

**完整逐命令输入输出表、特殊返回定义与示例：见 [docs/cli.md](docs/cli.md)。**
**课程覆盖矩阵：见 [docs/algorithm-index.md](docs/algorithm-index.md)。**

### 自动评测顺序

1. 执行 build.sh 与 test.sh；记录退出状态。
2. 用 --list 获取可调用名称，用 --help 查明输入输出协议。
3. 运行同名样例并 diff；自定义输入按数学性质核验（最短路距离、流守恒、正常染色等）。
4. 遇到 NO / NEGATIVE_CYCLE 是正常算法结论；退出 2 时先核查输入前提和显式限制。避免把约定的限制误认为未知错误。

本协议为本项目自主设计。老师未给出固定 Agent 测试协议，因此 README、命令列表、帮助与样例均作为公开接口说明。

## 2. 面向对象设计

实现遵循结构、算法、结果与 I/O 分离：

- Graph / Edge / AdjEdge 统一封装图的私有邻接表、逻辑边和稳定边 ID；方向和权重独立。GraphOperations 与 GraphPair 提供独立运算职责。
- Traversal、Connectivity、ShortestPaths、Euler、Matching、Coloring 等对象按算法问题组织，通过 const Graph& 读取数据；临时搜索状态在每次调用内初始化，求解不会改变原图。
- FlowNetwork 明确封装容量，MaxFlow 另建逐弧残量网络，避免重复求解污染原弧；DisjointSet 是生成树模块的共享数据结构。
- WeightedMatching 是最小权完美匹配的独立受限求解对象，被 Postman 与 TravelingSalesman 复用；Matching 的一般图最大基数匹配是不同的算法职责。
- 结果结构（PathResult、MatchingResult、TreeResult、FlowResult 等）携带可测试的结构化结果；无解、非法前提与算法结果分离。
- app/main.cpp 的 CommandRegistry 负责输入/输出和调度；库本身不读取 cin、不写 cout，因而可直接链接到其他 C++ 项目。
- 沿用本人原 OJ 源代码的核心控制流与命名，重构出处和限制记录在 [docs/source-audit.md](docs/source-audit.md)。完成本项目时使用 AI 辅助迁移、补全和测试，不虚构本人独立实现或官方 OJ 通过记录。

```text
include/graph/   # 图、算法对象和结果类型
src/             # 纯算法实现，无 main
app/main.cpp     # CLI 输入解析、调度和输出
scripts/         # build / run / test / test-cli
examples/        # 每个命令的 .in / .out
tests/           # C++ 性质测试和交叉验证
docs/            # 协议、范围、出处和验收
.github/workflows/ # push/PR 时运行测试
```

Module dependencies example: Postman → ShortestPaths + WeightedMatching + Euler; Coloring → Matching + Traversal; Connectivity → Traversal + MaxFlow. All algorithms depend on the shared graph representation, not the CLI.

## 3. C++ 库直接使用示例

```cpp
#include "graph/Graph.hpp"
#include "graph/ShortestPaths.hpp"

int main() {
    Graph G(3, true);
    G.addEdge(1, 2, 4);
    G.addEdge(2, 3, -1);
    ShortestPaths paths;
    auto ans = paths.bellmanFord(G, 1);
    return !ans.negativeCycle && ans.d[3] == 3 ? 0 : 1;
}
```

保存为 sample.cpp，构建后执行：

```bash
g++ -std=c++17 -Iinclude sample.cpp build/libgraph.a -o sample
./sample
```

## 4. 图数据模型

- `Graph(n, directed=false)`：n >= 0，顶点编号 1..n；边编号自 0 起，边权为 long long，默认 1。
- `addEdge(u,v,w)` 返回唯一边 ID。支持平行边、自环，图的方向与赋权独立。
- `neighbors(u)` 返回邻接项 (v,id)；`edge(id)` 返回逻辑边 (u,v,w)；`allEdges()` 只读访问全部逻辑边。添加边后，不应继续持有先前的引用。
- 算法通过 `const Graph&` 读取图，临时状态按调用初始化；不直接改变输入。无向图自环在邻接表中出现两次。
- 使用标准异常拒绝非法参数和不支持的图类型。空图支持不依赖起点的算法；要求起点的算法必须提供合法顶点。递归算法在很深的图上可能受系统栈大小限制。

## 5. 已实现算法与接口

n 表示顶点数，m 表示逻辑边数。以下为当前实现实际采用的复杂度（不含图的输入/输出成本；F 为最大流值，优先队列版以 log(m+1) 表示堆操作量）。

| 类 / 头文件 | 方法 | 条件 / 返回 | 时间 |
|---|---|---|---|
| Traversal | dfs(G,s) | 可达的顶点遍历顺序，有向/无向 | O(n+m) |
| Traversal | bfs(G,s) | order、d、parent；按边数计距离 | O(n+m) |
| Traversal | connectedComponents(G) | 无向图，各分量顶点 | O(n+m) |
| Traversal | isBipartite(G) | 无向图，可行时颜色 0/1 | O(n+m) |
| Connectivity | cutVerticesAndBridges(G) | 无向图，割点及桥的边 ID | O(n+m) |
| Connectivity | blocks(G) | 无向图，块的顶点集合；桥成二点块、孤立点为单点块；自环忽略 | O(n+m) |
| Connectivity | tarjan(G) | 有向图，包括所有单点 SCC | O(n+m) |
| Euler | hierholzer(G) | 有向/无向，返回 exists、vertices、edgeIds；孤立点不妨碍非空边集形成欧拉迹 | O(n+m) |
| ShortestPaths | dijkstra(G,s) | 所有边权非负 | O(n+m log(m+1)) |
| ShortestPaths | bellmanFord(G,s) | 有向/无向，允许负权，检测从 s 可达负环 | O(n(n+m)) |
| ShortestPaths | topologicalOrder(G) | 有向无环图；有圈抛异常 | O(n+m) |
| ShortestPaths | dagShortestPaths(G,s) | 有向无环图，允许负权 | O(n+m) |
| ShortestPaths | floydWarshall(G) | 全点对距离，检测任意负环 | O(n³) |
| ShortestPaths | johnson(G) | 全点对距离，允许负权、检测任意负环 | O(n² + nm log(m+1)) |
| SpanningTree | prim(G), kruskal(G) | 无向图，允许负权和不连通，返回最小生成森林 weight、components、edgeIds | O(n+m log(m+1)) |
| Matching | hungarian(G) | 二分图最大基数匹配（非带权指派） | O(n(n+m)) |
| Matching | hopcroftKarp(G) | 二分图分层增广 | O((n+m)√n) |
| Matching | blossom(G) | 一般无向图最大基数匹配，自环忽略 | O(n³+nm) |
| Matching | minimumEdgeCover(G) | 无向无自环图，有孤立点时 exists=false | O(n³+nm) |
| MaxFlow | fordFulkerson(N,s,t) | 整数非负容量，s != t，DFS 增广 | O((n+m)(F+1)) |
| MaxFlow | edmondsKarp(N,s,t) | 同上，BFS 增广 | O((n+m)(nm+1)) |

`SpanningTree.hpp` 同时提供独立 `DisjointSet(n)`（find、unite，按秩合并与路径压缩）。

### S3 补充算法

下表保留实际实现限制和保守复杂度。部分实现为直观重建工作结构的教学版，不能直接照抄教材针对优化实现的复杂度。

| 类 / 头文件 | 方法 | 条件 / 返回 | 时间上界 |
|---|---|---|---|
| GraphOperations | transpose(G), adjacencyMatrix(G) | 转置（无向图复制）与邻接重数矩阵；无向自环计两次 | O(n+m), O(n²+m) |
| GraphOperations | complement(G), hasCycle(G) | 单位权简单图补图；有向/无向判圈，平行边形成二边圈 | O(n²+m), O(n+m) |
| GraphPair | toggle_edges, complement, edge_counts, intersection_union_edge_counts | 两个同顶点集的简单无向图，惰性补图；每批边翻转前检查端点 | 每条翻转 O(log(m+1))，补图及查询 O(1) |
| Euler | fleury(G) | 无向图欧拉迹，优先走剩余图非桥边 | 保守 O(m²(n+m)) |
| Connectivity | weaklyConnectedComponents(G), strongOrientation(G) | 弱连通分量；无向图强连通定向（以 DFS 树为骨架，桥或不连通时不可行） | O(n+m) |
| Connectivity | edgeConnectivity(G), vertexConnectivity(G) | 无向全局连通度，最大流归约；点连通度以底层简单图计 | 保守多项式，上界为 O(n) / O(n²) 次 Edmonds–Karp；点拆分图有 O(n) 点、O(n+m) 弧 |
| ShortestPaths | repeatedSquaring(G) | min-plus 矩阵重复平方全点对最短路，检测任意负环 | O(n³ log(n+1)) |
| ShortestPaths | bottleneck(G) | 非负权全点对瓶颈距离，min-max Floyd | O(n³) |
| ShortestPaths | transitiveClosure(G) | 可达性（含零长路） | O(n³) |
| IndependentCoverDominating | maximalEdgeIndependentSet(G), approximateEdgeDominatingSet(G), approximateVertexCover(G) | 极大匹配、最小边支配 2-近似、最小点覆盖 2-近似；无向无自环 | O(n+m) |
| IndependentCoverDominating | approximateVertexIndependentSet(G) | 教材每轮选择剩余最小度顶点，输出极大独立集；保守保证最优值不超过解大小 × (Δ+1) | O(n²+m) |
| IndependentCoverDominating | approximateVertexDominatingSet(G) | 教材每轮选择剩余最大度顶点并删闭邻域，返回独立支配集；不声称该具体变体的对数近似比 | O(n²+m) |
| IndependentCoverDominating | setCoverDominatingSet(G) | 额外提供标准集合覆盖贪心，每轮最大化新覆盖顶点，已被覆盖顶点仍可选；调和数近似界 | O(n(n+m)+m log(m+1)) |
| Coloring | greedyVertex(G) | 按度降序取最小可用颜色，正常点染色 ≤ Δ+1，不保证最优 | O(n log(n+1)+n+m) |
| Coloring | bipartiteEdge(G) | 教材 DCEC，MDMatching + EulerPartition，正常 Δ 边染色 | 保守 O((m+1)(n+m)√(n+1))，非教材优化复杂度 |
| Coloring | mishraGries(G) | 简单无向图，极大扇、交替路径翻转、扇旋转，正常边染色 ≤ Δ+1 | O(n(Δ+1)+m(log(m+1)+n+Δ²)) |
| Planarity | dmp(G) | DMP 平面性判定；分块后构造嵌入，仅返回判定；平行边/自环投影为简单图 | 保守 O((n+m+1)³) |
| WeightedMatching | minimumWeightPerfectMatchingDP(G) | 偶数顶点完全无向图，至多 20 点，完全匹配精确最小权，支持负权 | O(m+k·2^k)，k 为匹配图顶点数 |
| Postman | chinesePostman(G) | 无向非负权，非孤立点连通，最多 20 奇度点；最优邮递员回路 | Dijkstra 若干次 + O(k·2^k) DP + 回路构造，k 为奇度点数 |
| TravelingSalesman | nearestNeighbor(G,s) | 完全非负度量图，最近邻近似（额外补充 CH6.4） | O(n³)，含度量验证 |
| TravelingSalesman | christofides(G,s) | 完全非负度量图，MST + 精确匹配 + 欧拉捷径，3/2 近似；MST 奇度点 ≤20 | O(n³+k·2^k)，k 为 MST 奇度点数 |

其中近似算法以简单无向图为教材理论对象；允许平行边的接口按重数度数运行。图权不参与无权集合、染色、平面性算法。

### 输出约定

- 顶点索引数组通常长 n+1，索引 0 不表示图顶点。BFS 不可达为 -1，无前驱 0。
- 带权最短路的不可达为 `ShortestPaths::INF`（LLONG_MAX），有限距离不得等于该保留值；无前驱为 0。可达负环或全图负环依算法作用域通过 `negativeCycle=true` 返回，此时距离/前驱容器为空。有限整数的中间加减超出 long long 范围时抛出 overflow_error（包括重赋权过程），不能把输入任意极值解释为有效有限距离。
- `TreeResult.components` 是原图连通分量数，连通非空图为 1；森林边数应为 n-components。权值总和溢出抛异常。
- `EulerResult.exists=false` 表示没有欧拉迹；有边时成功的边 ID 数等于 m。零边图返回单点 1（n>0）或空序列（n=0）。
- `MatchingResult.match[u]=0` 为未匹配；匹配边 ID 唯一，每对匹配顶点只输出一次。二分图算法自动找二分划分，非二分图拒绝执行。平行边存在时选对应任一逻辑边。
- `FlowNetwork(n)` 封装有向容量图，通过 addArc(u,v,capacity) 添加弧。容量必须为非负 long long；多条同向或相反方向弧均独立保留。MaxFlow 返回 value（最大流值）、flow（按原弧 ID 的流量）、sourceSide（最终剩余网络中从 s 可达顶点，即最小割源侧）；总流溢出抛异常。
- 除非明确指定，返回序列顺序不是唯一的。测试验证性质而不是要求固定解。
- 点独立、点覆盖、点支配算法返回顶点集合；边独立及边支配返回原图边 ID。点染色数组长 n+1、索引 0 不用；边染色按边 ID 索引，颜色从 1 开始。
- OrientationResult.arcs 按原图边 ID 编号，包含定向后的 u,v,w；空图与单点图按可行处理。全局连通度对空图及单点图约定返回 0，完全简单图点连通度 n-1。
- PostmanResult 包含 exists、cost、vertices、edgeIds、pairs（匹配的奇度点）。edgeIds 是原图边 ID，可重复。超过奇度点数限制抛 length_error，而非返回伪造的最优解。
- WeightedMatchingResult 的 pairs 为输入图顶点对，edgeIds 为输入图边 ID；权和超出 long long 则抛异常。Christofides 返回环的顶点顺序（起点重复）；空图返回空序列，单点图约定返回 [s,s]，长度 0。近似比依赖非负度量与精确匹配，程序检查完全图、简单性、非负权和三角不等式。

## 6. 测试内容（固定随机种子）

- S1：基础图、空图、重边、自环、非法参数、重复调用；1..5 顶点全部 1099 张简单无向图，按定义验证割点与桥。
- S2：同 1099 张图枚举验证块；350 组随机图，欧拉迹按穷举、SCC 按双向可达、最短路按多种算法交叉比较、生成森林按枚举边集验证。
- 匹配：1..6 顶点全部 33867 张简单无向图，与子集穷举最大匹配对照；二分图时三种算法同时核验，并检查最小边覆盖。
- 流：400 组随机测试与匹配共用批次，按枚举割验证 FF / EK，另外核查逐弧容量、守恒、源汇流及最小割。
- 负边、可达与不可达负环、DAG 有环异常、溢出、反向弧、平行弧等边界用例。
- S3 高阶：33867 张六点以内简单图验证正常染色与平面性（小图禁用 K5/K3,3 minor 穷举）；其中 1099 张五点以内图另外验证独立集、支配集与覆盖的可行性及保守近似界。300 组固定随机批次包括二分多重图、点/边染色、近似集合、邮递员闭迹状态空间精确对照、Fleury 与 Hierholzer 对照；其中 60 个随机简单图另做禁用 minor 对照。
- S3 扩展：1099 张五点以内简单图，枚举定义检验点/边连通度，并检查强连通定向、补图与判圈；160 组随机多重图以及小规模度量 TSP 排列穷举（Christofides 3/2 界），500 次随机 GraphPair 翻转/补图操作。
- S3 补充最短路：重复平方与 Floyd 交叉、传递闭包以 BFS 验证、瓶颈距离通过阈值过滤后的可达性验证。
- S4：全部 52 个 CLI 样例、每个命令的双入口帮助、特殊结果、非法输入、方向、工作目录独立性均自动检查。
- 上述自建测试已在 Linux/g++（GitHub Actions）与 macOS/clang++（实机从 GitHub 全新克隆）通过，不代表通过老师官方 OJ 或任意规模输入。未完成大规模压力测试。

## 7. 实现限制与提交前核对

核心课程模块已实现或有明确受限实现；未完成通用多项式最小权完美匹配算法。课堂范围由本学年周历、CH 教材、TC 24–25 章及历史辅助课件核对，CH6.4 TSP 等为扩展项，不将其认定为本学年课堂必做。统一 CLI、逐算法标准输入输出示例以及本地干净目录验证已完成。GitHub 公开仓库已发布，真实远程克隆、Linux 自动化测试和 macOS 实机测试均已通过；macOS 云端任务被取消，不计作 CI 通过；老师正式测试尚未执行。

源码迁移与出处说明见 [docs/source-audit.md](docs/source-audit.md)；验收记录见 [docs/verification.md](docs/verification.md)，后续维护约定见 AGENTS.md。
