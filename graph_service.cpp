#include "graph_service.h"

#include "bst.h"
#include "graph.h"
#include "graph_bfs.h"
#include "hash.h"
#include "paper.h"
#include "search_service.h"

#include <cstring>
#include <iostream>

namespace {

bool graphAndIndexesReady = false;

template <std::size_t N>
bool isTerminated(const char (&text)[N]) {
    return std::memchr(text, '\0', N) != nullptr;
}

bool validIndex(int index) {
    return index >= 0 && index < g_papers.length;
}

}  // namespace

bool rebuildGraphAndSearchIndexes() {
    // 先使旧图失效。任何后续检查失败都不能把旧下标当成新论文。
    graphAndIndexesReady = false;
    clearPaperGraph();
    rebuildSearchIndexes();

    if (g_papers.length < 0 || g_papers.length > MAX_PAPERS) {
        std::cerr << "统一重建失败：论文列表长度无效。\n";
        return false;
    }

    for (int i = 0; i < g_papers.length; ++i) {
        const Paper& paper = g_papers.data[i];
        if (!isTerminated(paper.title) || !isTerminated(paper.authors) ||
            !isTerminated(paper.abstractSnippet)) {
            std::cerr << "统一重建失败：下标 " << i << " 的论文字段缺少字符串结束符。\n";
            return false;
        }
        for (int k = 0; k < MAX_KEYWORDS; ++k) {
            if (!isTerminated(paper.keywords[k])) {
                std::cerr << "统一重建失败：下标 " << i << " 的关键词缺少字符串结束符。\n";
                return false;
            }
        }
    }

    // 阶段二的构建接口返回 void，因此核对构建结果而不默认它们成功。
    // 重复 ID/标题沿用原索引策略：保留当前顺序表中第一次出现的记录。
    for (int i = 0; i < g_papers.length; ++i) {
        const Paper& paper = g_papers.data[i];
        const int hashIndex = searchHash(paper.id);
        if (!validIndex(hashIndex) || hashIndex > i ||
            g_papers.data[hashIndex].id != paper.id) {
            std::cerr << "统一重建失败：ID 哈希索引校验失败。\n";
            return false;
        }
        const int titleIndex = searchBST(paper.title);
        if (!validIndex(titleIndex) || titleIndex > i ||
            std::strcmp(g_papers.data[titleIndex].title, paper.title) != 0) {
            std::cerr << "统一重建失败：标题 BST 索引校验失败。\n";
            return false;
        }
    }

    if (!buildPaperGraph()) {
        clearPaperGraph();
        std::cerr << "统一重建失败：论文关联图构建失败，相关论文查询暂不可用。\n";
        return false;
    }
    graphAndIndexesReady = true;
    return true;
}

void displayRelatedPapersById(int paperId) {
    if (!graphAndIndexesReady || !isPaperGraphBuilt() ||
        g_papers.length < 0 || g_papers.length > MAX_PAPERS) {
        std::cout << "论文关联图或搜索索引尚未就绪，请重新加载数据。\n";
        return;
    }

    const int startIndex = searchHash(paperId);
    if (startIndex == -1) {
        std::cout << "未找到 ID 为 " << paperId << " 的论文。\n";
        return;
    }
    if (!validIndex(startIndex) || g_papers.data[startIndex].id != paperId) {
        graphAndIndexesReady = false;
        clearPaperGraph();
        std::cerr << "相关论文查询失败：搜索索引已失效，请重新加载数据。\n";
        return;
    }

    int result[MAX_PAPERS];
    const int count = bfsPaperGraph(startIndex, result, MAX_PAPERS);
    if (count <= 0 || count > g_papers.length || result[0] != startIndex) {
        std::cerr << "相关论文查询失败：BFS 返回结果无效。\n";
        return;
    }
    bool seen[MAX_PAPERS] = {};
    for (int i = 0; i < count; ++i) {
        if (!validIndex(result[i]) || seen[result[i]]) {
            std::cerr << "相关论文查询失败：BFS 返回了非法或重复下标。\n";
            return;
        }
        seen[result[i]] = true;
    }

    std::cout << "BFS 访问顺序（包含起始论文，共 " << count << " 篇）：\n"
              << "按共享关键词关系逐层扩展，结果包含间接关联论文。\n";
    for (int i = 0; i < count; ++i) {
        std::cout << "第 " << i + 1 << " 篇"
                  << (i == 0 ? "（起始论文）" : "") << ":\n";
        displayPaperDetail(result[i]);
        std::cout << '\n';
    }
    if (count == 1) {
        std::cout << "该论文为孤立论文，没有共享关键词的相关论文。\n";
    }
}
