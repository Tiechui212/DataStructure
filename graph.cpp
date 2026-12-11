#include "graph.h"

#include <algorithm>
#include <cstring>
#include <iostream>

namespace {

int graphHeads[MAX_PAPERS];
GraphEdge graphEdgePool[MAX_GRAPH_EDGES];
int graphEdgeCount = 0;
bool graphBuilt = false;

const GraphEdge INVALID_EDGE{};  // 使用成员默认值，兼容 C++11。

bool isValidPaperIndex(int paperIndex) {
    return paperIndex >= 0 && paperIndex < g_papers.length;
}

bool hasDirectedEdge(int from, int to) {
    int edgeIndex = graphHeads[from];
    while (edgeIndex != -1) {
        if (graphEdgePool[edgeIndex].to == to) {
            return true;
        }
        edgeIndex = graphEdgePool[edgeIndex].next;
    }
    return false;
}

bool appendUndirectedEdgeUnchecked(int firstPaperIndex,
                                   int secondPaperIndex) {
    if (graphEdgeCount > MAX_GRAPH_EDGES - 2) {
        return false;
    }

    GraphEdge& forward = graphEdgePool[graphEdgeCount];
    forward.to = secondPaperIndex;
    forward.next = graphHeads[firstPaperIndex];
    graphHeads[firstPaperIndex] = graphEdgeCount;
    ++graphEdgeCount;

    GraphEdge& backward = graphEdgePool[graphEdgeCount];
    backward.to = firstPaperIndex;
    backward.next = graphHeads[secondPaperIndex];
    graphHeads[secondPaperIndex] = graphEdgeCount;
    ++graphEdgeCount;

    return true;
}

}  // namespace

void clearPaperGraph() {
    std::fill(graphHeads, graphHeads + MAX_PAPERS, -1);
    graphEdgeCount = 0;
    graphBuilt = false;
}

bool shareKeyword(const Paper& first, const Paper& second) {
    for (int i = 0; i < MAX_KEYWORDS; ++i) {
        if (first.keywords[i][0] == '\0') {
            continue;
        }

        for (int j = 0; j < MAX_KEYWORDS; ++j) {
            if (second.keywords[j][0] == '\0') {
                continue;
            }
            if (std::strcmp(first.keywords[i], second.keywords[j]) == 0) {
                return true;
            }
        }
    }
    return false;
}

bool addUndirectedPaperEdge(int firstPaperIndex,
                            int secondPaperIndex) {
    if (!isValidPaperIndex(firstPaperIndex) ||
        !isValidPaperIndex(secondPaperIndex) ||
        firstPaperIndex == secondPaperIndex) {
        return false;
    }

    if (hasDirectedEdge(firstPaperIndex, secondPaperIndex)) {
        return true;
    }

    if (!appendUndirectedEdgeUnchecked(firstPaperIndex,
                                       secondPaperIndex)) {
        std::cerr << "论文关联图添加边失败：边池容量不足。\n";
        return false;
    }
    return true;
}

bool buildPaperGraph() {
    clearPaperGraph();

    if (g_papers.length < 0 || g_papers.length > MAX_PAPERS) {
        std::cerr << "论文关联图构建失败：顺序表长度无效。\n";
        return false;
    }

    // 只遍历 i < j，每对论文最多添加一次无向边，因此无需额外的
    // MAX_PAPERS x MAX_PAPERS 布尔矩阵。
    for (int i = 0; i < g_papers.length; ++i) {
        for (int j = i + 1; j < g_papers.length; ++j) {
            if (!shareKeyword(g_papers.data[i], g_papers.data[j])) {
                continue;
            }
            if (!appendUndirectedEdgeUnchecked(i, j)) {
                std::cerr << "论文关联图构建失败：边池容量不足。\n";
                clearPaperGraph();
                return false;
            }
        }
    }

    graphBuilt = true;
    return true;
}

int firstGraphEdge(int paperIndex) {
    if (!graphBuilt || !isValidPaperIndex(paperIndex)) {
        return -1;
    }
    return graphHeads[paperIndex];
}

const GraphEdge& getGraphEdge(int edgeIndex) {
    if (!graphBuilt || edgeIndex < 0 || edgeIndex >= graphEdgeCount) {
        return INVALID_EDGE;
    }
    return graphEdgePool[edgeIndex];
}

int paperGraphEdgeCount() {
    return graphEdgeCount;
}

bool isPaperGraphBuilt() {
    return graphBuilt;
}
