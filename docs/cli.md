# 统一命令行评测协议

## 基本约定

先执行 `bash scripts/build.sh` 或直接使用 `bash scripts/run.sh <命令>`（必要时自动构建）。以下所有命令均是 `bash scripts/run.sh` 后的子命令；命令参数按表填写。

- U：仅无向；D：仅有向；U/D(U) 或 U/D(D)：均支持，括号是默认。可用 `--directed` 或 `--undirected` 选择。与算法前提冲突则退出 2。GraphPair、DSU 不接受方向选项。
- G：输入首行 n m，随后 m 条边。S：首行 n m s，即指定起点。F：首行 n m s t，指定源汇。表中 2 表示每条边 u v，3 表示 u v w，w 是权重（容量用于 F）。每行可用空白分隔 token，输入结束后不允许其他 token。n,m,q 非负；顶点为 1..n；输入的边按顺序编号 0..m-1。空图允许无需起点的算法；TSP 空图特例 n=0,m=0,s=1 返回空路线。
- 所有整数为十进制，负权仅在相应算法前提允许时接受。权重/容量使用 long long；顶点、边数及操作数使用 int。CLI 不设置假定 OJ 规模限制，实际受资源、递归栈及各算法显式限制约束。
- `counted`：一行先输出数目 k，再输出恰好 k 个整数；空集合为单独的 0。普通数组不加长度前缀，空数组输出空行。集合型结果按升序规范化，分量字典序排列；路径和回路保留真实遍历顺序，不排序。
- 矩阵每行 n 个 token，共 n 行。最短路和瓶颈距离中的不可达为 INF；BFS 不可达是 -1；无前驱或未匹配为 0。颜色从 1 开始（判二分图时使用 0/1）。
- 正常结果退出 0，即便 NO / NEGATIVE_CYCLE。非法参数、图类型不符、数值溢出及超出 DP 限制退出 2，stderr 以 ERROR: 开头，stdout 空；其他捕获的运行异常退出 3。系统进程被杀死/栈耗尽等不保证退出 3。
- CLI 不打印交互提示；stdout 仅数据（--help / --list 除外）。首次构建的日志仅写 stderr。
- 每个命令均有 `examples/<命令>.in` 与 `.out`。以下链接可查看输入、预期输出。多解算法的输出可能因边输入顺序而变化，应按合法性与目标值验收，不应将本样例的边 ID 序列强加到其他输入上。

## 全部命令（52）

| 命令/样例 | 输入 | 方向 | 输出（分号表示下一行或后续行） |
|---|---|---|---|
| `adjacency-matrix` ([in](../examples/adjacency-matrix.in) / [out](../examples/adjacency-matrix.out)) | G,2 | U/D(U) | 邻接矩阵，元素为邻接重数 |
| `transpose` ([in](../examples/transpose.in) / [out](../examples/transpose.out)) | G,3 | U/D(D) | n m；m 行 u v w |
| `complement` ([in](../examples/complement.in) / [out](../examples/complement.out)) | G,2 | U/D(U) | n m；m 行 u v 1；要求简单图 |
| `has-cycle` ([in](../examples/has-cycle.in) / [out](../examples/has-cycle.out)) | G,2 | U/D(U) | YES/NO |
| `dfs` ([in](../examples/dfs.in) / [out](../examples/dfs.out)) | S,2 | U/D(U) | counted 遍历顺序 |
| `bfs` ([in](../examples/bfs.in) / [out](../examples/bfs.out)) | S,2 | U/D(U) | n 个距离；counted 遍历顺序；n 个前驱 |
| `connected-components` ([in](../examples/connected-components.in) / [out](../examples/connected-components.out)) | G,2 | U | 分量数；每个分量一行 counted 顶点 |
| `bipartite` ([in](../examples/bipartite.in) / [out](../examples/bipartite.out)) | G,2 | U | YES；n 个颜色，或者 NO（无后续行） |
| `cut-vertices` ([in](../examples/cut-vertices.in) / [out](../examples/cut-vertices.out)) | G,2 | U | counted 割点 |
| `bridges` ([in](../examples/bridges.in) / [out](../examples/bridges.out)) | G,2 | U | counted 桥的 ID |
| `cut-vertices-bridges` ([in](../examples/cut-vertices-bridges.in) / [out](../examples/cut-vertices-bridges.out)) | G,2 | U | counted 割点；counted 桥的 ID |
| `blocks` ([in](../examples/blocks.in) / [out](../examples/blocks.out)) | G,2 | U | 块数；每块 counted 顶点 |
| `tarjan` ([in](../examples/tarjan.in) / [out](../examples/tarjan.out)) | G,2 | D | SCC 数；每个分量 counted 顶点 |
| `weak-components` ([in](../examples/weak-components.in) / [out](../examples/weak-components.out)) | G,2 | U/D(D) | 分量数；每个分量 counted 顶点 |
| `strong-orientation` ([in](../examples/strong-orientation.in) / [out](../examples/strong-orientation.out)) | G,2 | U | YES；m 行 u v（原边 ID 顺序），或者 NO |
| `edge-connectivity` ([in](../examples/edge-connectivity.in) / [out](../examples/edge-connectivity.out)) | G,2 | U | 全局边连通度 |
| `vertex-connectivity` ([in](../examples/vertex-connectivity.in) / [out](../examples/vertex-connectivity.out)) | G,2 | U | 全局点连通度 |
| `fleury` ([in](../examples/fleury.in) / [out](../examples/fleury.out)) | G,2 | U | YES；counted 顶点路径；counted 边 ID 路径，或者 NO |
| `hierholzer` ([in](../examples/hierholzer.in) / [out](../examples/hierholzer.out)) | G,2 | U/D(U) | 同 fleury |
| `dijkstra` ([in](../examples/dijkstra.in) / [out](../examples/dijkstra.out)) | S,3 | U/D(U) | n 个距离；仅非负权 |
| `bellman-ford` ([in](../examples/bellman-ford.in) / [out](../examples/bellman-ford.out)) | S,3 | U/D(D) | n 个距离，或 NEGATIVE_CYCLE（从 s 可达） |
| `topological-sort` ([in](../examples/topological-sort.in) / [out](../examples/topological-sort.out)) | G,2 | D | YES；counted 拓扑序，或 NO（有向圈） |
| `dag-shortest-paths` ([in](../examples/dag-shortest-paths.in) / [out](../examples/dag-shortest-paths.out)) | S,3 | D | n 个距离；必须是 DAG |
| `floyd-warshall` ([in](../examples/floyd-warshall.in) / [out](../examples/floyd-warshall.out)) | G,3 | U/D(D) | 全点对距离矩阵，或 NEGATIVE_CYCLE（全图） |
| `johnson` ([in](../examples/johnson.in) / [out](../examples/johnson.out)) | G,3 | U/D(D) | 同 floyd-warshall |
| `repeated-squaring` ([in](../examples/repeated-squaring.in) / [out](../examples/repeated-squaring.out)) | G,3 | U/D(D) | 同 floyd-warshall |
| `bottleneck` ([in](../examples/bottleneck.in) / [out](../examples/bottleneck.out)) | G,3 | U/D(U) | 全点对瓶颈距离矩阵；非负权 |
| `transitive-closure` ([in](../examples/transitive-closure.in) / [out](../examples/transitive-closure.out)) | G,2 | U/D(D) | 可达性 0/1 矩阵；对角线为 1 |
| `prim` ([in](../examples/prim.in) / [out](../examples/prim.out)) | G,3 | U | 总权重 分量数；counted 森林边 ID |
| `kruskal` ([in](../examples/kruskal.in) / [out](../examples/kruskal.out)) | G,3 | U | 同 prim |
| `hungarian` ([in](../examples/hungarian.in) / [out](../examples/hungarian.out)) | G,2 | U | 匹配数；n 个伙伴编号；counted 边 ID；要求二分图 |
| `hopcroft-karp` ([in](../examples/hopcroft-karp.in) / [out](../examples/hopcroft-karp.out)) | G,2 | U | 同 hungarian |
| `blossom` ([in](../examples/blossom.in) / [out](../examples/blossom.out)) | G,2 | U | 匹配数；n 个伙伴编号；counted 边 ID |
| `minimum-edge-cover` ([in](../examples/minimum-edge-cover.in) / [out](../examples/minimum-edge-cover.out)) | G,2 | U | YES；counted 边 ID，或者 NO（孤立点）；不支持自环 |
| `weighted-matching-dp` ([in](../examples/weighted-matching-dp.in) / [out](../examples/weighted-matching-dp.out)) | G,3 | U | 总权重；匹配对数；每对一行 u v；counted 边 ID；偶数点完全图，最多 20 点 |
| `ford-fulkerson` ([in](../examples/ford-fulkerson.in) / [out](../examples/ford-fulkerson.out)) | F,3 | D | 最大流值；m 个逐弧流量；counted 最小割源侧顶点 |
| `edmonds-karp` ([in](../examples/edmonds-karp.in) / [out](../examples/edmonds-karp.out)) | F,3 | D | 同 ford-fulkerson |
| `maximal-edge-independent-set` ([in](../examples/maximal-edge-independent-set.in) / [out](../examples/maximal-edge-independent-set.out)) | G,2 | U | counted 边 ID |
| `approx-edge-dominating-set` ([in](../examples/approx-edge-dominating-set.in) / [out](../examples/approx-edge-dominating-set.out)) | G,2 | U | counted 边 ID |
| `approx-vertex-independent-set` ([in](../examples/approx-vertex-independent-set.in) / [out](../examples/approx-vertex-independent-set.out)) | G,2 | U | counted 顶点 |
| `approx-vertex-cover` ([in](../examples/approx-vertex-cover.in) / [out](../examples/approx-vertex-cover.out)) | G,2 | U | counted 顶点 |
| `approx-vertex-dominating-set` ([in](../examples/approx-vertex-dominating-set.in) / [out](../examples/approx-vertex-dominating-set.out)) | G,2 | U | counted 顶点（教材剩余最大度版） |
| `set-cover-dominating-set` ([in](../examples/set-cover-dominating-set.in) / [out](../examples/set-cover-dominating-set.out)) | G,2 | U | counted 顶点（额外的标准 set cover 版） |
| `greedy-vertex-coloring` ([in](../examples/greedy-vertex-coloring.in) / [out](../examples/greedy-vertex-coloring.out)) | G,2 | U | 实际使用颜色数；n 个顶点颜色 |
| `bipartite-edge-coloring` ([in](../examples/bipartite-edge-coloring.in) / [out](../examples/bipartite-edge-coloring.out)) | G,2 | U | 颜色数；m 个边颜色（DCEC） |
| `misra-gries` ([in](../examples/misra-gries.in) / [out](../examples/misra-gries.out)) | G,2 | U | 颜色数；m 个边颜色（Misra–Gries，仅简单图） |
| `dmp` ([in](../examples/dmp.in) / [out](../examples/dmp.out)) | G,2 | U | YES/NO |
| `chinese-postman` ([in](../examples/chinese-postman.in) / [out](../examples/chinese-postman.out)) | G,3 | U | YES；成本；counted 顶点闭迹；counted 原边 ID 路径（可重复）；奇度匹配对数及每对 u v；或 NO |
| `nearest-neighbor` ([in](../examples/nearest-neighbor.in) / [out](../examples/nearest-neighbor.out)) | S,3 | U | 旅行成本；counted 顶点环（含重复起点） |
| `christofides` ([in](../examples/christofides.in) / [out](../examples/christofides.out)) | S,3 | U | 同 nearest-neighbor；MST 奇度点最多 20 |
| `graph-pair` ([in](../examples/graph-pair.in) / [out](../examples/graph-pair.out)) | 特殊 | 无选项 | 每个查询一行两个数 |
| `dsu` ([in](../examples/dsu.in) / [out](../examples/dsu.out)) | 特殊 | 无选项 | 每个操作一行结果 |

完整算法前提和实际复杂度见 [README](../README.md) 的算法表。以上 CLI 无权命令忽略权重概念，输入只接收两个端点。Dijkstra 示例：

```bash
bash scripts/run.sh dijkstra < examples/dijkstra.in
bash scripts/run.sh dijkstra --directed < examples/dijkstra.in
```

### GraphPair 操作序列

初始为两个 n 顶点的空简单无向图。首行 `n q`，随后 q 个操作。

- `toggle g k u1 v1 ... uk vk`：翻转第 g 个图中 k 条边，g 为 1 或 2。端点不要求已排序；每次翻转按顺序生效。无输出。
- `complement g`：对第 g 个图取补图。无输出。
- `counts`：输出两图的边数。
- `intersection-union`：输出交集边数与并集边数。

见 [graph-pair.in](../examples/graph-pair.in) / [graph-pair.out](../examples/graph-pair.out)。

### DSU 操作序列

首行 `n q`；初始所有顶点独立。随后 q 个操作：

- `unite u v`：成功合并返回 YES，原先同集合返回 NO。
- `same u v`：是否同集合 YES/NO。
- `find u`：当前代表元（不是承诺最小元素，具体由按秩合并决定）。

见 [dsu.in](../examples/dsu.in) / [dsu.out](../examples/dsu.out)。

## 如何核验其他输入

- 向量、矩阵或目标值可与独立参考结果比较。森林检查覆盖、无圈、总权重及分量数。Euler/邮递员检查每条边 ID 与相邻顶点对应、覆盖要求、权和和是否闭合。
- 匹配验证互为伙伴、边存在、端点不相交及相应最大/最小目标值；二分图匹配可以交叉验证。流检查逐弧非负容量约束、内部守恒、源汇净流与割容量相等。
- 近似问题检查可行解和已声明的理论界，不能要求最优；教材最大度支配集变体不声称标准 set-cover 的调和数界。
- 正常染色验证每个邻接/关联冲突确实不同色及颜色上界。DCEC 应使用 Δ 色（空图零色），Misra–Gries 和贪心点染色不声称最优。
- 平面性、连通度使用独立可行/不可行实例验证；更多自动交叉与穷举检查在 tests/。

一键样例验证：`bash scripts/test-cli.sh`。每个命令都有同名输入和输出文件，包括预期退出 0 的正常样例；额外无解与非法输入用例在 test-cli.sh。
