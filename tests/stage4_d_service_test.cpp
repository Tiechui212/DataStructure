#include "graph_service.h"
#include "bst.h"
#include "editor.h"
#include "graph.h"
#include "graph_bfs.h"
#include "hash.h"
#include "loader.h"
#include "merge.h"
#include "sort.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Capture {
    std::ostringstream text;
    std::streambuf* previous;
    Capture() : previous(std::cout.rdbuf(text.rdbuf())) {}
    ~Capture() { std::cout.rdbuf(previous); }
};

void fixture() {
    g_papers.length = 7;
    const int ids[] = {1102, 1001, 509, 77, -4, 9999, 201};
    const char* titles[] = {"Zulu", "Alpha", "Middle", "Bridge", "Island", "Separate", "Pair"};
    const char* keywords[][3] = {
        {"alpha", "beta", ""}, {"alpha", "beta", "gamma"},
        {"beta", "gamma", "delta"}, {"delta", "", ""},
        {"unique", "", ""}, {"pair", "", ""}, {"pair", "", ""}
    };
    for (int i = 0; i < 7; ++i) {
        Paper& paper = g_papers.data[i];
        paper = Paper{};
        paper.id = ids[i];
        std::strcpy(paper.title, titles[i]);
        paper.year = 2020 + i % 3;
        paper.citations = 100 - i;
        // 有意留下关键词空槽，不能只遍历前 keywordCount 个位置。
        for (int k = 0; k < 3; ++k) {
            std::strcpy(paper.keywords[2 * k], keywords[i][k]);
            if (keywords[i][k][0] != '\0') ++paper.keywordCount;
        }
    }
}

void checkIndexes() {
    for (int i = 0; i < g_papers.length; ++i) {
        int firstId = 0;
        while (g_papers.data[firstId].id != g_papers.data[i].id) ++firstId;
        int firstTitle = 0;
        while (std::strcmp(g_papers.data[firstTitle].title, g_papers.data[i].title) != 0) ++firstTitle;
        require(searchHash(g_papers.data[i].id) == firstId, "ID index mismatch");
        require(searchBST(g_papers.data[i].title) == firstTitle, "title index mismatch");
    }
}

std::vector<int> reachableIds(int id) {
    int result[MAX_PAPERS];
    int count = bfsPaperGraph(searchHash(id), result, MAX_PAPERS);
    std::vector<int> ids;
    std::set<int> visited;
    for (int i = 0; i < count; ++i) {
        require(result[i] >= 0 && result[i] < g_papers.length, "BFS invalid index");
        require(visited.insert(result[i]).second, "BFS repeated node");
        ids.push_back(g_papers.data[result[i]].id);
    }
    return ids;
}

void checkGraph() {
    // 用关键词集合交集独立核对邻接关系、方向和重复边。
    int arcs = 0;
    for (int i = 0; i < g_papers.length; ++i) {
        std::set<std::string> words;
        for (int k = 0; k < MAX_KEYWORDS; ++k) {
            if (g_papers.data[i].keywords[k][0]) words.insert(g_papers.data[i].keywords[k]);
        }
        std::set<int> expected;
        for (int j = 0; j < g_papers.length; ++j) {
            if (i == j) continue;
            for (int k = 0; k < MAX_KEYWORDS; ++k) {
                if (words.count(g_papers.data[j].keywords[k])) {
                    expected.insert(j);
                    break;
                }
            }
        }
        std::set<int> actual;
        for (int edge = firstGraphEdge(i); edge != -1; edge = getGraphEdge(edge).next) {
            require(actual.insert(getGraphEdge(edge).to).second, "duplicate edge");
            ++arcs;
        }
        require(actual == expected, "keyword graph differs from independent oracle");
    }
    require(arcs == paperGraphEdgeCount(), "edge counter mismatch");
}

void testNotReady() {
    fixture();
    Capture output;
    displayRelatedPapersById(1102);
    require(output.text.str().find("尚未就绪") != std::string::npos, "unbuilt graph was traversed");
}

void testOriginal() {
    require(loadPapers("papers.txt") && g_papers.length == 50, "original data load failed");
    require(rebuildGraphAndSearchIndexes(), "original rebuild failed");
    checkIndexes();
    checkGraph();
    require(reachableIds(1001).front() == 1001, "ID treated as array index");
}

void testSmallGraph() {
    fixture();
    require(rebuildGraphAndSearchIndexes(), "fixture rebuild failed");
    checkIndexes();
    checkGraph();
    require(paperGraphEdgeCount() == 10, "shared keywords created duplicate edges");
    require(reachableIds(1102) == std::vector<int>({1102, 509, 1001, 77}), "cycle BFS order mismatch");
    require(reachableIds(-4) == std::vector<int>({-4}), "isolated paper mismatch");
    require(reachableIds(9999) == std::vector<int>({9999, 201}), "component leak");
    Capture output;
    displayRelatedPapersById(-4);
    displayRelatedPapersById(123456);
    require(output.text.str().find("孤立论文") != std::string::npos, "isolated message missing");
    require(output.text.str().find("未找到 ID 为 123456") != std::string::npos, "missing ID message missing");
}

void testRepeatedAndEmpty() {
    fixture();
    require(rebuildGraphAndSearchIndexes(), "first rebuild failed");
    const std::vector<int> first = reachableIds(1102);
    require(rebuildGraphAndSearchIndexes() && paperGraphEdgeCount() == 10, "rebuild accumulated edges");
    require(reachableIds(1102) == first, "repeated BFS order changed");
    g_papers.length = 0;
    require(rebuildGraphAndSearchIndexes() && isPaperGraphBuilt(), "empty rebuild failed");
    require(paperGraphEdgeCount() == 0 && searchHash(1102) == -1 && searchBST("Zulu") == -1,
            "empty rebuild retained old graph or indexes");
}

void testInvalidData() {
    for (int kind = 0; kind < 6; ++kind) {
        fixture();
        require(rebuildGraphAndSearchIndexes(), "valid rebuild failed");
        if (kind == 0) g_papers.length = -1;
        if (kind == 1) g_papers.length = MAX_PAPERS + 1;
        if (kind == 2) std::memset(g_papers.data[0].title, 'x', sizeof g_papers.data[0].title);
        if (kind == 3) std::memset(g_papers.data[0].keywords[5], 'x', sizeof g_papers.data[0].keywords[5]);
        if (kind == 4) std::memset(g_papers.data[0].authors, 'x', sizeof g_papers.data[0].authors);
        if (kind == 5) std::memset(g_papers.data[0].abstractSnippet, 'x', sizeof g_papers.data[0].abstractSnippet);
        require(!rebuildGraphAndSearchIndexes(), "invalid data accepted");
        require(!isPaperGraphBuilt() && paperGraphEdgeCount() == 0, "failure retained old graph");
        Capture output;
        displayRelatedPapersById(1102);
        require(output.text.str().find("尚未就绪") != std::string::npos, "BFS used failed build");
    }
    fixture();
    require(rebuildGraphAndSearchIndexes(), "failed rebuild could not recover");
}

void testAddDelete() {
    fixture();
    require(rebuildGraphAndSearchIndexes(), "fixture rebuild failed");
    std::istringstream input("1203\nAdded\nAuthor\nalpha\n\n\n\n\n\n2026\n7\nAbstract\n");
    std::streambuf* previous = std::cin.rdbuf(input.rdbuf());
    bool added;
    { Capture output; added = addPaperInteractive(); }
    std::cin.rdbuf(previous);
    require(added && rebuildGraphAndSearchIndexes(), "add/rebuild failed");
    require(reachableIds(1203).size() == 5, "new paper missing from graph");
    require(deletePaperById(1001) && rebuildGraphAndSearchIndexes(), "delete/rebuild failed");
    require(searchHash(1001) == -1 && searchBST("Alpha") == -1, "deleted paper still indexed");
    checkIndexes();
    checkGraph();
    require(reachableIds(1203).size() == 4, "deleted paper still traversed");
}

void testSort() {
    const SortKey keys[] = {SortKey::YearDesc, SortKey::CitationsDesc, SortKey::TitleAsc};
    for (SortKey key : keys) {
        fixture();
        sortPapers(g_papers, key);
        require(rebuildGraphAndSearchIndexes(), "sort/rebuild failed");
        checkIndexes();
        checkGraph();
        std::vector<int> ids = reachableIds(1102);
        std::sort(ids.begin(), ids.end());
        require(ids == std::vector<int>({77, 509, 1001, 1102}), "sort changed reachable papers");
    }
}

void testMergeAndDuplicates() {
    fixture();
    std::unique_ptr<PaperList> imported(new PaperList);
    std::unique_ptr<PaperList> merged(new PaperList);
    imported->length = 2;
    imported->data[0] = g_papers.data[0];
    std::strcpy(imported->data[0].title, "Conflicting");
    imported->data[1].id = 4200;
    std::strcpy(imported->data[1].title, "Imported");
    std::strcpy(imported->data[1].keywords[5], "alpha");
    sortPapers(g_papers, SortKey::TitleAsc);
    sortPapers(*imported, SortKey::TitleAsc);
    require(mergeSortedPaperLists(g_papers, *imported, *merged, SortKey::TitleAsc, true), "merge failed");
    g_papers = *merged;
    require(g_papers.length == 8 && rebuildGraphAndSearchIndexes(), "merge rebuild failed");
    checkIndexes();
    checkGraph();
    require(reachableIds(4200).size() == 5, "imported association missing");
    require(std::strcmp(g_papers.data[searchHash(1102)].title, "Zulu") == 0, "merge kept wrong duplicate");

    fixture();
    g_papers.data[7] = g_papers.data[0];
    ++g_papers.length;
    require(rebuildGraphAndSearchIndexes(), "duplicate ID/title should follow existing index policy");
    checkIndexes();
    require(reachableIds(1102).size() == 5, "duplicate record was not a distinct graph node");
}

void testFailedLoadAndReload() {
    fixture();
    require(rebuildGraphAndSearchIndexes(), "fixture rebuild failed");
    std::ofstream invalid("build/stage4_invalid.txt");
    invalid << "header\nmalformed\n";
    invalid.close();
    require(!loadPapers("build/stage4_invalid.txt"), "malformed load accepted");
    require(g_papers.length == 7 && isPaperGraphBuilt(), "failed load destroyed current data/graph");
    require(reachableIds(1102).size() == 4, "failed load changed BFS");
    require(loadPapers("papers.txt") && rebuildGraphAndSearchIndexes(), "reload failed");
    require(searchHash(1102) == -1 && g_papers.length == 50, "reload retained fixture ID");
    checkIndexes();
    checkGraph();
}

void testCompleteGraph() {
    g_papers.length = MAX_PAPERS;
    for (int i = 0; i < MAX_PAPERS; ++i) {
        Paper& paper = g_papers.data[i];
        paper = Paper{};
        paper.id = 10000 + i;
        const std::string title = "Capacity " + std::to_string(i);
        std::strcpy(paper.title, title.c_str());
        std::strcpy(paper.keywords[0], "shared");
    }
    require(rebuildGraphAndSearchIndexes(), "maximum graph rebuild failed");
    require(paperGraphEdgeCount() == MAX_PAPERS * (MAX_PAPERS - 1), "complete graph edge count wrong");
    require(reachableIds(10000).size() == MAX_PAPERS, "maximum BFS truncated");
    require(!addUndirectedPaperEdge(0, MAX_PAPERS), "invalid endpoint accepted");
    require(addUndirectedPaperEdge(0, 1), "existing edge failed at capacity");
    require(paperGraphEdgeCount() == MAX_GRAPH_EDGES, "existing edge consumed capacity");
}

}  // namespace

int main() {
    try {
        const char* names[] = {"unbuilt service", "original 50 papers", "cycle, components, isolated and missing ID",
            "repeat and empty rebuild", "invalid data clears graph and recovers", "add and delete shifted indexes",
            "all three sorts", "merge and duplicate policies", "failed load and reload", "1000-node complete graph"};
        void (*tests[])() = {testNotReady, testOriginal, testSmallGraph, testRepeatedAndEmpty, testInvalidData,
            testAddDelete, testSort, testMergeAndDuplicates, testFailedLoadAndReload, testCompleteGraph};
        for (int i = 0; i < 10; ++i) {
            tests[i]();
            std::cout << "PASS " << names[i] << '\n';
        }
        std::cout << "SUMMARY 10 passed, 0 failed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
