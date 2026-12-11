// 仅在独立故障注入测试中替代依赖，绝不链接进正式程序。
#include "graph_service.h"
#include "graph.h"
#include "graph_bfs.h"
#include "bst.h"
#include "hash.h"
#include "search_service.h"

#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
enum Failure { None, Hash, Bst, Graph, BfsEmpty, BfsInvalid, BfsDuplicate, StaleHash };
Failure failure = None;
bool built = false;
bool indexesRebuilt = false;
int graphCalls = 0;
int bfsCalls = 0;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Capture {
    std::ostringstream text;
    std::streambuf* previous;
    Capture() : previous(std::cout.rdbuf(text.rdbuf())) {}
    ~Capture() { std::cout.rdbuf(previous); }
};

void reset(Failure mode) {
    failure = mode;
    graphCalls = bfsCalls = 0;
    built = indexesRebuilt = false;
    g_papers.length = 2;
    for (int i = 0; i < 2; ++i) {
        g_papers.data[i] = Paper{};
        g_papers.data[i].id = 1001 + i;
        std::strcpy(g_papers.data[i].title, i == 0 ? "Alpha" : "Beta");
    }
}
}  // namespace

void rebuildSearchIndexes() { indexesRebuilt = true; }
int searchHash(int id) {
    if (failure == Hash) return -1;
    if (failure == StaleHash) return MAX_PAPERS;
    for (int i = 0; i < g_papers.length; ++i) if (g_papers.data[i].id == id) return i;
    return -1;
}
int searchBST(const char* title) {
    if (failure == Bst) return -1;
    for (int i = 0; i < g_papers.length; ++i) if (std::strcmp(g_papers.data[i].title, title) == 0) return i;
    return -1;
}
void clearPaperGraph() { built = false; }
bool isPaperGraphBuilt() { return built; }
bool buildPaperGraph() {
    require(indexesRebuilt, "graph built before indexes");
    ++graphCalls;
    // 模拟边池耗尽后留下半张图，服务层仍必须清空它。
    built = true;
    return failure != Graph;
}
int bfsPaperGraph(int start, int result[], int) {
    ++bfsCalls;
    if (failure == BfsEmpty) return 0;
    result[0] = start;
    result[1] = failure == BfsInvalid ? MAX_PAPERS : (failure == BfsDuplicate ? start : 1 - start);
    return 2;
}
void displayPaperDetail(int index) { std::cout << "ID: " << g_papers.data[index].id << '\n'; }

int main() {
    try {
        int passed = 0;
        for (Failure mode : {Hash, Bst, Graph}) {
            reset(mode);
            require(!rebuildGraphAndSearchIndexes(), "dependency failure reported success");
            require(!built, "failed rebuild retained partial graph");
            require(graphCalls == (mode == Graph ? 1 : 0), "graph built after invalid index");
            Capture output;
            displayRelatedPapersById(1001);
            require(bfsCalls == 0 && output.text.str().find("尚未就绪") != std::string::npos,
                    "BFS called after dependency failure");
            ++passed;
        }
        std::cout << "PASS hash, BST and graph/edge-pool failure paths\n";

        for (Failure mode : {BfsEmpty, BfsInvalid, BfsDuplicate}) {
            reset(None);
            require(rebuildGraphAndSearchIndexes(), "recovery failed");
            failure = mode;
            Capture output;
            displayRelatedPapersById(1001);
            require(bfsCalls == 1 && output.text.str().find("BFS 访问顺序") == std::string::npos,
                    "malformed BFS output displayed");
            ++passed;
        }
        std::cout << "PASS empty, invalid and duplicate BFS output rejected\n";

        reset(None);
        require(rebuildGraphAndSearchIndexes(), "rebuild failed");
        {
            Capture output;
            displayRelatedPapersById(9999);
            require(bfsCalls == 0 && output.text.str().find("未找到") != std::string::npos,
                    "missing ID invoked BFS");
        }
        ++passed;
        std::cout << "PASS missing ID does not invoke BFS\n";

        failure = StaleHash;
        displayRelatedPapersById(1001);
        require(!built && bfsCalls == 0, "stale ID index invoked BFS");
        ++passed;
        std::cout << "PASS stale ID index disables graph\n";

        reset(None);
        require(rebuildGraphAndSearchIndexes(), "final recovery failed");
        {
            Capture output;
            displayRelatedPapersById(1001);
            require(bfsCalls == 1 && output.text.str().find("ID: 1001") != std::string::npos,
                    "valid query did not recover");
        }
        ++passed;
        std::cout << "PASS valid rebuild recovers query\n";
        std::cout << "SUMMARY " << passed << " passed, 0 failed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
