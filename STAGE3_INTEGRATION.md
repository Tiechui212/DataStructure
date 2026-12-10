# 阶段三 D：菜单与集成

## 交付内容

- 菜单 8、9、10 分别调用三种排序，并在顺序变化后重建哈希和 BST 索引。
- 菜单 11 将第二个文件独立加载到堆上的 `PaperList`，不会覆盖当前数据。
- 两个列表按用户选择的同一标准排序后调用线性合并，可选择按 ID 去重。
- 加载失败、输入无效、容量超限或内存不足时，当前 `g_papers` 保持不变。
- 合并成功后统一提交结果、重建搜索索引并显示列表，菜单 5 可继续保存。

## 编译

```powershell
g++ -std=c++11 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 main.cpp paper.cpp loader.cpp editor.cpp storage.cpp hash.cpp bst.cpp search_service.cpp sort.cpp merge.cpp stage3_service.cpp -o app.exe
```

## 验证

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build_stage3_d_tests.ps1
```

测试覆盖三种排序后的索引联动、第二列表加载、普通合并、去重保留第一列表记录、错误文件名、容量超限失败、合并后显示与保存。
