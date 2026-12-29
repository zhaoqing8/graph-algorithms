# S4 验收记录（公开交付版）

## 已实际执行

- g++ / C++17：scripts/build.sh，生成静态库和独立 CLI。
- scripts/test.sh：基础图结构与重复调用测试；33867 张六点以内简单图的匹配穷举验证；1099 张小图的割点、桥、块与连通度对照；高级算法测试（染色、平面性、近似集合、邮递员）；固定随机种子交叉验证、TSP 小规模最优值、GraphPair 显式对照。具体范围见 README。
- scripts/test-cli.sh：52 个公开命令发现及同名样例，逐命令两种 help 入口，17 个额外正常结果（无解、负环、不可达与空图等），25 个非法/不适用输入的异常出口，非仓库工作目录运行。
- 将候选文件提交到一次性的本地测试 Git 仓库，真实执行 git clone 到全新目录；冷启动 run.sh 自动构建，Dijkstra stdout 与样例完全一致。之后完整 scripts/test.sh 全部通过，构建后 git status --porcelain 为空。仅是本地 Git 模拟，不是远程 GitHub。
- 独立复核 Dijkstra 示例 `0 2 3 7`；静态库和 CLI 分离（main 不进入 libgraph.a）。

## 远程发布与跨平台验收（2026-12-27 至 2026-12-29）

- 公开仓库：[zhaoqing8/graph-algorithms](https://github.com/zhaoqing8/graph-algorithms)，默认分支 `main`。源代码验收基准提交 [`64f6fc7`](https://github.com/zhaoqing8/graph-algorithms/commit/64f6fc7387ff9d21970496af1e7e750ddc23c726)（155 个文件，远程 Git 文件树与本地 S4 一致）。
- Linux/g++：2026-12-27 [GitHub Actions 记录](https://github.com/zhaoqing8/graph-algorithms/actions/runs/52113424180)，从远程仓库检出后运行完整 `bash scripts/test.sh`，构建和全部测试通过（任务耗时 21 秒）。
- macOS/clang++ 云端：同一次工作流中的 macOS 任务两次被取消；首次有 GitHub 内部服务器错误、托管运行器未分配以及 ARM64 容量不足的注释。不能将其计为代码测试失败或 CI 通过；整个工作流显示 Failure。
- macOS/clang++ 实机：2026-12-29，本人在 MacBook 的临时目录执行 `git clone https://github.com/zhaoqing8/graph-algorithms.git`，进入全新仓库后执行 `CXX=clang++ bash scripts/test.sh`。根据本人提供的终端截图，远程克隆成功，静态库和 CLI 构建成功，Advanced、Cross-checks、Core、Extension、Matching/flow、CLI 全部输出 passed，未见报错。截图未单独记录 shell 退出码。
- 两种环境的测试均覆盖 52 个命令、17 个额外正常结果、25 个拒绝输入，包含 33867 张图的高级图算法和匹配穷举检验，以及 1099 张小规模图的交叉检验等。上述日期为实际验收日期，后续仅更新本记录、README 和 AGENTS 文档，不更改受测代码、脚本、样例或 CI 配置。

## 验收边界

- 已实际通过 Linux 远程和 macOS 实机自建测试；macOS 云端 CI 仍为取消，老师正式评测尚未执行。
- 本项目没有获得助教 Agent 的具体固定格式；采取可发现命令、帮助、README、逐算法样例和退出码作为公开协议。
- 加权完美匹配 DP 最多支持 20 个顶点；邮递员/Christofides 对应最多 20 个奇度点。超过限制会报告异常，非多项式加权 Blossom。
- 递归 DFS 类算法可能受到极深图的栈空间限制；整数运算超范围会显式报错。未做大规模极限性能验证。
- 不包含原始上传压缩包、原 OJ 的二进制文件、私有身份/路径或构建产物。实际来源和 AI 辅助改造记录见 source-audit.md；公开发布已获本人确认，不对第三方材料的许可作未经核实的保证。
- 未实际成功调用独立 Codex CLI；当前实现及测试由本对话的协作环境完成。
