#pragma once

// 论文加载、增删、排序或合并成功后统一调用。
// 先重建 BST/哈希索引，再完整重建关联图；失败时返回 false 并禁用 BFS。
bool rebuildGraphAndSearchIndexes();

// 用 ID 哈希定位起点，显示包含起始论文的 BFS 访问顺序和论文详情。
// 未重建、构建失败或 ID 不存在时只提示，不启动遍历。
void displayRelatedPapersById(int paperId);
