# Codex 工程任务说明

## 目标

依据问求三课程图算法范围建设 C++17 OOP 算法库，优先面向对象、复用真实 OJ 代码和可靠测试。当前 S4 候选交付版，不能称作完整提交版本。先阅读 README.md 和 docs/source-audit.md。

## 编码约定

- 模仿用户已上传的非 gpt 命名 C++ 文件中可观察的风格：显式标准库头文件，4 空格缩进，独立的 else/else if，结构化绑定（C++17），n/m/u/v/adj、d/low/parent/match、Q/S 等符合算法语境的简洁命名。
- Graph、Traversal、Connectivity 等职责分离，算法输入 const Graph&，算法状态由当次求解管理，原图不被求解器改动。顶点 1..n，稳定边 ID 0 起；不重复构建多个永久图表示。
- 保留原逻辑、辅助函数名与控制流，必要时为正确性、通用性和封装修改。头文件不写 using namespace std；实现文件可用。记录实际复用来源与修改，不把 GPT 命名文件认定为本人手写，不虚构评测结果。
- 用户的 problemSolving_3.zip 请在工程目录外私下解压并读取，仅迁移确需源码；不要将原压缩包、可执行文件、macOS 元数据或私有路径提交 Git。外部来源需核验署名和许可。

## 下一阶段 S5 与维护

1. 从 README、docs/cli.md、docs/algorithm-index.md 核对所有既有接口；不要破坏 52 个命令的输入输出兼容性。
2. 修改后执行 bash scripts/test.sh。新增命令须添加对应 examples/name.in、examples/name.out、帮助及文档；务必保留性质测试而非只比较样例输出。
3. 中国邮递员和 Christofides 必须显式保留加权匹配 DP 的 20 奇度点限制，不冒充通用多项式加权 Blossom。
4. 发布前核查临时文件、身份信息、代码出处与权限；本人审核 GitHub 仓库名、可见性和内容。未经用户确认不创建公开远程仓库、不推送、不提交评测链接。
5. 发布后从真实远程仓库干净克隆，运行测试并验证 Actions、仓库可访问性，再由本人确认最终提交。
