# OJ 原始源码审计（2026-12-27）

输入：用户上传的 problemSolving_3.zip。只读提取源码；未执行压缩包内二进制、未改动原文件。忽略编译产物、macOS 资源文件。16 个非空 C++ 文件（约 1822 行），1 个 Python 文件（417 行），1 个空 C++ 文件。其中 4 个文件名带 gpt，不能直接认定为本人手写。对其余文件亦不推断来源，公开前需确认必要的署名与许可。

用 g++ -std=c++17 -fsyntax-only 检查非空 C++：15 通过、1 失败（3.2.cpp）；这不代表完整编译链接或测试、OJ 通过。Python ast.parse 通过。

| 源码 | 内容 | 复用策略 / 边界 |
|---|---|---|
| 1.2.cpp | GraphPair；惰性补图、交并集边计数 | 保留独立对象，补端点规范化、graph_id 与简单图前提检查 |
| 1.1.gpt.cpp | DFS / 连通 | 来源待确认，不作为本人手写风格证据 |
| 1.2.gpt.cpp | DFS 二分图 | 来源待确认，优先使用 3.1.cpp |
| 1.3.gpt.cpp | Graph/度/连通分支 | 来源待确认 |
| 1.4.gpt.cpp | Graph 边增删查询 | 来源待确认 |
| 3.1.cpp | GraphAlgorithms，割点、BFS 判二分、Hierholzer | 已迁移割点及二分图逻辑至 S1，新增桥；Euler 下一步迁移，补空图定义及边 ID 序列 |
| 3.2.cpp | 重复 BFS 全点对距离 | 两处容器初始化编译错误，且没有完成 q 查询；仅迁移 BFS 通用思路，S1 已实现单源 BFS |
| 5.1.cpp | 点双连通分量 | 移除全局变量、封装 DFS，明确孤立点、自环约定 |
| 5.2.cpp | Hopcroft–Karp | 优先保留 HKInit/HKBFS/HKDFS 的分层增广思想与命名；还需审计层次、停机、匹配输出 |
| 8.1.cpp | Dijkstra 与题目计数 | 提取优先队列松弛，丢弃题目专用计数；不允许负权，添加前驱、不可达与溢出处理 |
| 8.2.cpp | Johnson（Bellman–Ford + Dijkstra） | 保留势函数与重赋权思路；新增负环检查、不可达标志、溢出保护，移除异或输出 |
| 10.1.cpp | 隐式完全图最大生成树（Prim 思想） | 改为一般图最小生成树接口；不能直接把最大生成树当最小 |
| 10.2.cpp | Tarjan SCC | 保存完整分量，而非仅计数大小大于 1 的 SCC |
| 11.1.cpp | Ford–Fulkerson DFS 增广流 | 保留 DFS 增广结构；矩阵版流量聚合、int 容量与固定 minr 改为逐弧 long long 残量表示；检查 s != t |
| 11.2.cpp | Graph；瓶颈最短路、二分增广匹配、割点、欧拉 | 瓶颈距离作为附加能力；匹配需测试，割点和欧拉优先 3.1.cpp（稳定边 ID）；矩阵不默认持久存储 |
| 13.1.cpp | 一般图 Blossom、最小边覆盖输出 | 保留 markPath/lca/findPath/augment 核心；拆分最大匹配与边覆盖，孤立点不能访问 adj[i][0] |
| 13.2.cpp | 空文件 | 不作为任何算法的已有实现 |
| test.py | Python Graph 综合模板：DFS、BFS、分量、判二分、欧拉存在性、Kruskal、Dijkstra、Prim、Floyd、Bellman–Ford、割点桥、块、SCC、增广匹配、Edmonds–Karp、DSU | 作为跨语言参考，不能直接宣称已经通过 C++ 库测试。特别注意无向边仅在 edges 存一次时 Bellman–Ford 的双向松弛、Floyd 的负权自环与负环、父顶点代替父边造成重边桥误判、输入代码与类定义的分离 |

## 暂无直接可复用完整源码的重点

DAG 最短路/拓扑排序、Fleury、强连通定向、点/边连通度、邮递员最小权完美匹配模块、四类近似集合算法、二分图边染色、Mishra–Gries、贪心点染色、DMP。根据已确认课程清单继续补全；不把一般图最大匹配当成最小权完美匹配，不把一般贪心染色当成最优染色。

## S1 迁移记录

- Graph：按 3.1.cpp、11.2.cpp 的私有 n/adj/边 ID 习惯，重新封装统一图容器。
- Traversal::isBipartite：实际改造自 3.1.cpp 的 is_bipartite；DFS/BFS 参考现有算法风格新写。
- Connectivity::cutVerticesAndBridges：实际改造自 3.1.cpp 的 dfs 和 articulation_points，扩展桥的判断和结果类型，保留父边 ID。
- 测试：自环、重边、非法端点、空图、有向性、重复调用，并穷举 1..5 顶点的全部简单无向图，对照删除顶点/边的连通分量定义检查割点和桥。当前没有重跑旧 OJ 的官方评测。

没有把原始 OJ 文件、编译产物或历史对话放入新工程。上传源码原件保持不变。

## S2 迁移结果

- Euler::hierholzer：实际迁移 3.1.cpp 的游标、used 标记和栈算法；新增有向图处理、边 ID 顺序和空图约定。
- Connectivity::blocks：从 5.1.cpp 封装 vertex stack 和 low-link；以父边 ID 排除树边，单点块明确定义、自环忽略。
- Connectivity::tarjan：从 10.2.cpp 迁移 DFSSCC 的发现时间、low 和栈，返回分量而非题目专属计数。
- ShortestPaths：Dijkstra 从 8.1.cpp / 8.2.cpp 提取堆松弛，Johnson 从 8.2.cpp 改造势与重赋权；Bellman-Ford、Floyd 结合 test.py；DAG 最短路和拓扑排序独立新增。统一负环、不可达和溢出语义。
- SpanningTree：Prim 参考 10.1.cpp 和 test.py（原前者为最大生成树而非最小），改用基于边的堆；Kruskal 和 DSU 从 Python 思路改写。
- Matching：保留 13.1.cpp 的 markPath/lca/findPath/augment，改为私有辅助函数及通用结果；13.1.cpp 的最小边覆盖构造拆成独立调用；5.2.cpp 的 HK BFS/DFS 层次思想及方法名保留，改用统一顶点编号；二分图 DFS 增广沿 11.2.cpp / test.py 的增广路方法，简化为从左部递归。
- MaxFlow：11.1.cpp 的 DFS 增广与 test.py 的 BFS 增广改造成统一残量弧工作对象；返回逐原弧流量和最小割。
- 11.2.cpp 的瓶颈距离、1.2.cpp 的 GraphPair 尚未迁移，不能列为完成。原始题目特化输入输出没有搬入库。

已运行现有及新增全部测试。详细计数见项目 README；未重跑官方 OJ。新写/迁移代码未依赖另一个成功运行的 Codex CLI 会话。

## S3 结果

- CH3.3：Fleury 独立新增，同 S2 Hierholzer 共享 EulerResult。
- CH6.3：中国邮递员实现最短路、奇度点完美匹配、扩边与欧拉回路构造。共享 WeightedMatching 子集 DP 精确求解，但 k≤20；未实现任意规模多项式加权花算法，不能混称为完整多项式实现。
- CH6.4：最近邻点、Christofides–Serdyukov 作为扩展；后者共享上述受限匹配。课堂是否实际讲授仍未确认。
- CH7.3：强连通定向；弱连通分量、连通度采用图结构与流模块归约。
- CH8：算法 8.2–8.5；8.1 最小边覆盖在 S2 已实现。8.5 的剩余诱导图最大度版本照教材实现，另提供标准集合覆盖版本，不把后者的理论保证错误归给前者。
- CH9：DCEC（9.1、9.2、9.3），Misra–Gries（9.4），按度降序贪心点染色（9.5）。未以一般贪心边染色替代。
- CH10：DMP（10.1）按片段、固定点、可嵌入面和插入路构造，按块处理非双连通图；未用必要边数界冒充充分判据。
- TC25：min-plus 重复平方及传递闭包新增。
- 原有 OJ：实际迁移 1.2.cpp 的 GraphPair 惰性补图与 C 计数；11.2.cpp 的瓶颈距离改造为全点对 min-max 距离。添加统一 GraphOperations。
- S3 完成主要剩余模块；所有算法均为本地实现，原始档案与外部教材未随工程公开。详细复杂度与限制见 README，完整 CLI 仍为 S4。

## S4 交付层

- 新写 app/main.cpp：独立 CommandRegistry、严格解析、算法结果输出、错误出口；算法类保持不依赖输入输出。
- 52 个命令的示例由已知小图的数学结果及合法结构预先确定，再实际运行核对。未用运行输出直接充当所有预期答案。
- tests/ 中已有性质、穷举和交叉验证全部保留；test-cli.sh 增加命令发现、帮助、标准输入输出、异常、无解和独立工作目录检查。
- README、docs/cli.md 及 docs/algorithm-index.md 为自主设计的评测协议；非老师预先规定的接口。
- GitHub Actions 工作流已配置，未在未发布仓库上冒充远程检查成功。独立 Codex CLI 之前无法启动，迁移与补全工作由当前协作环境实现。
