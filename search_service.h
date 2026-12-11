#pragma once

// 只重建 ID 哈希索引和标题 BST。
// 正式菜单在数据变化后统一调用 graph_service.h 中的
// rebuildGraphAndSearchIndexes()，同时刷新图中的论文下标。
void rebuildSearchIndexes();

// 显示顺序表中指定下标的论文详情，非法下标会提示错误。
void displayPaperDetail(int paperIndex);
