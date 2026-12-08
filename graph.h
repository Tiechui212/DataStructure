#pragma once

#include "paper.h"

// 无向完全图最多包含 MAX_PAPERS * (MAX_PAPERS - 1) 条有向邻接边。
// 边池在 graph.cpp 中静态分配，不占用函数调用栈。
constexpr int MAX_GRAPH_EDGES = MAX_PAPERS * (MAX_PAPERS - 1);

struct GraphEdge {
    int to = -1;    // 邻接论文在 g_papers.data 中的下标
    int next = -1;  // 同一邻接链中的下一条边下标
};

// 清空邻接表头、边池计数和构建状态。
void clearPaperGraph();

// 两篇论文至少存在一个完全相同的非空关键词时返回 true。
bool shareKeyword(const Paper& first, const Paper& second);

// 添加一条无向边。非法下标、自环或边池容量不足时返回 false；
// 已存在的边不会重复添加，并视为成功。
bool addUndirectedPaperEdge(int firstPaperIndex, int secondPaperIndex);

// 根据当前 g_papers 重建论文关联图。构建前会清空旧图；
// 顺序表长度无效或边池容量不足时返回 false，并留下空图。
bool buildPaperGraph();

// 返回论文邻接链的第一条边下标；图未构建或论文下标非法时返回 -1。
int firstGraphEdge(int paperIndex);

// 返回指定边。下标非法时返回一个 to 和 next 均为 -1 的只读哨兵边。
const GraphEdge& getGraphEdge(int edgeIndex);

// 提供给测试、统计和报告使用的只读状态接口。
int paperGraphEdgeCount();
bool isPaperGraphBuilt();
