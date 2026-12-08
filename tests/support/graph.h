#pragma once

#include "paper.h"

struct GraphEdge {
    int to;
    int next;
};

void clearPaperGraph();
bool shareKeyword(const Paper& a, const Paper& b);
bool buildPaperGraph();
int firstGraphEdge(int paperIndex);
const GraphEdge& getGraphEdge(int edgeIndex);
void testSetGraphSize(int nodeCount);
bool testAddUndirectedEdge(int first, int second);
