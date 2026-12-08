#include "graph.h"

namespace {

const int MAX_TEST_EDGES = MAX_PAPERS * 2;
int heads[MAX_PAPERS];
int tails[MAX_PAPERS];
GraphEdge edges[MAX_TEST_EDGES];
int edgeCount = 0;
const GraphEdge invalidEdge = {-1, -1};

bool addDirectedEdge(int from, int to) {
    if (edgeCount >= MAX_TEST_EDGES) {
        return false;
    }
    edges[edgeCount].to = to;
    edges[edgeCount].next = -1;
    if (heads[from] == -1) {
        heads[from] = edgeCount;
    } else {
        edges[tails[from]].next = edgeCount;
    }
    tails[from] = edgeCount;
    ++edgeCount;
    return true;
}

}

void clearPaperGraph() {
    for (int i = 0; i < MAX_PAPERS; ++i) {
        heads[i] = -1;
        tails[i] = -1;
    }
    edgeCount = 0;
}

bool shareKeyword(const Paper&, const Paper&) {
    return false;
}

bool buildPaperGraph() {
    return true;
}

int firstGraphEdge(int paperIndex) {
    if (paperIndex < 0 || paperIndex >= g_papers.length) {
        return -1;
    }
    return heads[paperIndex];
}

const GraphEdge& getGraphEdge(int edgeIndex) {
    if (edgeIndex < 0 || edgeIndex >= edgeCount) {
        return invalidEdge;
    }
    return edges[edgeIndex];
}

void testSetGraphSize(int nodeCount) {
    g_papers.length = nodeCount;
    clearPaperGraph();
}

bool testAddUndirectedEdge(int first, int second) {
    if (first < 0 || second < 0 || first >= g_papers.length ||
        second >= g_papers.length || edgeCount + 2 > MAX_TEST_EDGES) {
        return false;
    }
    return addDirectedEdge(first, second) && addDirectedEdge(second, first);
}
