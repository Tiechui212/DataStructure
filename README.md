# DataStructure

## 编译与运行

在项目目录执行（需要 g++，C++11）：

```powershell
g++ -std=c++11 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 main.cpp paper.cpp loader.cpp editor.cpp storage.cpp hash.cpp bst.cpp search_service.cpp sort.cpp merge.cpp stage3_service.cpp graph.cpp graph_bfs.cpp graph_service.cpp -o app.exe
.\app.exe
```

菜单 1 从当前目录加载 `papers.txt`。菜单 6 按整数 ID 查找，菜单 7 按完整标题精确查找，两者均显示论文详情。
标题查找区分大小写，重复标题返回顺序表中的第一篇。
加载、添加、删除成功后自动重建 ID 哈希索引、标题 BST 和论文关联图。菜单 5 保存到 `papers_saved.txt`。

菜单 8 至 10 分别按年份、引用次数和标题排序，排序后自动重建搜索索引和图。菜单 11 从独立文件加载第二个论文列表，按选择的标准排序并合并；直接回车使用示例文件 `papers_import.txt`。合并失败时当前数据和图保持不变。

菜单 12 输入论文整数 ID，经哈希索引定位起点，按 BFS 顺序显示当前连通分量的论文详情。起始论文排第一，结果也包含经过多条共享关键词边发现的间接关联论文；孤立论文只显示自身。关键词采用区分大小写的完整字符串匹配，空关键词不建立关联。没有找到 ID 或图构建失败时只提示，不执行遍历。

所有修改论文位置或内容的正式菜单统一调用 `rebuildGraphAndSearchIndexes()`。以后新增修改功能也应调用此入口，避免仅更新索引而继续使用旧图。

### Windows 控制台中文乱码

程序输出 UTF-8。如果菜单中的中文显示为乱码，先退出当前程序，再在包含 `app.exe` 和 `papers.txt` 的项目目录中执行下面的命令。VS Code 的 PowerShell 终端也可以直接执行。

```powershell
cmd.exe /d /c "chcp 65001 >nul && .\app.exe"
```

这条命令先将当前控制台的代码页切换为 UTF-8（65001），成功后再启动程序。已有的 `app.exe` 可以直接使用，无需重新编译。

## ID 查找流程测试

```powershell
python tests/id_flow_test.py .\app.exe
```

测试使用临时目录和数据副本，覆盖未加载、命中、未命中、非法输入、增删、
哈希冲突、删除后的下标移动、重载、空数据和 EOF，不修改原始数据。

## 阶段四 D 验收

```powershell
.\build_stage4_tests.ps1 -Compiler '你的 g++.exe 路径' -Python '你的 python.exe 路径'
```

脚本以 C++11 和 `-Wall -Wextra -pedantic -Werror` 编译正式程序、真实模块集成测试及独立故障注入测试，然后运行菜单端到端测试和原有 ID/阶段三菜单回归。正式程序生成在 `build/app.exe`，可在项目根目录执行 `.\build\app.exe`；测试记录写入 `tests/stage4_d_test_results.txt`。测试入口和故障替代实现均不参与正式构建。

接入说明、验收结果和复杂度分析见 [阶段四 D 集成报告](STAGE4_INTEGRATION.md)。
