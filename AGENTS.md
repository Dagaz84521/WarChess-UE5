# 仓库约定

## 本地调试工具永不提交

- 用户明确要求：调试工具只保留在本地，永远不提交到 Git。
- 此要求涵盖调试网页、服务、启动脚本、工具说明、截图、运行产物，以及工具在 UE Source 中的入口；不能只忽略网页目录而提交配套入口。
- 新增本地调试工具放在 `Tools/LocalDebug/`，现有移动调试工具位于 `Tools/MovementDebugger/`；必须在 UE 模块内编译的本地调试入口放在 `Source/WarChess/Private/LocalDebug/`。这些位置均由 `.gitignore` 忽略。
- 现有 `Source/WarChess/Private/Tests/MovementDebugSession.cpp` 同样只保留在本地。
- 不得使用 `git add -f` 绕过忽略规则。提交前检查暂存文件，排除其他位置的本地调试工具。
- 正式功能代码及其自动化测试按任务正常提交；本条不要求忽略整个 Tests 目录。
