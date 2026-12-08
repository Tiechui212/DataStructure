#include "graph_bfs.h"
#include "graph.h"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void runCase(const std::string& name, void (*test)(), int& passed) {
    test();
    ++passed;
    std::cout << "PASS " << name << '\n';
}

void testQueueInitialization() {
    IndexQueue queue;
    initQueue(queue);
    require(queue.front == 0 && queue.rear == 0 && queue.size == 0,
            "queue initialization failed");
    require(isQueueEmpty(queue), "new queue is not empty");
    require(!isQueueFull(queue), "new queue is full");
    int value = 77;
    require(!dequeue(queue, value), "empty queue allowed dequeue");
    require(value == 77, "failed dequeue changed output");
}

void testQueueFullAndWrap() {
    IndexQueue queue;
    initQueue(queue);
    for (int i = 0; i < MAX_PAPERS; ++i) {
        require(enqueue(queue, i), "queue rejected valid enqueue");
    }
    require(isQueueFull(queue), "queue did not report full");
    require(!enqueue(queue, MAX_PAPERS), "full queue allowed enqueue");

    for (int i = 0; i < 400; ++i) {
        int value = -1;
        require(dequeue(queue, value) && value == i, "queue FIFO failed");
    }
    for (int i = MAX_PAPERS; i < MAX_PAPERS + 400; ++i) {
        require(enqueue(queue, i), "queue wrap enqueue failed");
    }
    for (int expected = 400; expected < MAX_PAPERS + 400; ++expected) {
        int value = -1;
        require(dequeue(queue, value) && value == expected, "queue wrap FIFO failed");
    }
    require(isQueueEmpty(queue), "queue did not become empty");
}

void testInvalidStartAndCapacity() {
    testSetGraphSize(3);
    int result[3] = {41, 42, 43};
    require(bfsPaperGraph(-1, result, 3) == 0, "negative start accepted");
    require(bfsPaperGraph(3, result, 3) == 0, "out-of-range start accepted");
    require(bfsPaperGraph(0, nullptr, 3) == 0, "null result accepted");
    require(bfsPaperGraph(0, result, 0) == 0, "zero capacity accepted");
    require(result[0] == 41 && result[1] == 42 && result[2] == 43,
            "invalid BFS changed result");
}

void testIsolatedNode() {
    testSetGraphSize(4);
    int result[4] = {};
    const int count = bfsPaperGraph(2, result, 4);
    require(count == 1 && result[0] == 2, "isolated node BFS failed");
}

void testCycle() {
    testSetGraphSize(4);
    require(testAddUndirectedEdge(0, 1), "edge add failed");
    require(testAddUndirectedEdge(0, 2), "edge add failed");
    require(testAddUndirectedEdge(1, 2), "edge add failed");
    require(testAddUndirectedEdge(2, 3), "edge add failed");
    int result[4] = {};
    const int count = bfsPaperGraph(0, result, 4);
    const int expected[4] = {0, 1, 2, 3};
    require(count == 4, "cycle BFS count failed");
    for (int i = 0; i < count; ++i) {
        require(result[i] == expected[i], "cycle BFS order failed");
    }
}

void testConnectedComponents() {
    testSetGraphSize(7);
    require(testAddUndirectedEdge(0, 1), "edge add failed");
    require(testAddUndirectedEdge(1, 2), "edge add failed");
    require(testAddUndirectedEdge(3, 4), "edge add failed");
    require(testAddUndirectedEdge(4, 5), "edge add failed");
    int result[7] = {};
    const int count = bfsPaperGraph(3, result, 7);
    require(count == 3 && result[0] == 3 && result[1] == 4 && result[2] == 5,
            "connected component BFS failed");
}

void testLimitedCapacity() {
    testSetGraphSize(5);
    require(testAddUndirectedEdge(0, 1), "edge add failed");
    require(testAddUndirectedEdge(1, 2), "edge add failed");
    require(testAddUndirectedEdge(2, 3), "edge add failed");
    require(testAddUndirectedEdge(3, 4), "edge add failed");
    int result[3] = {};
    const int count = bfsPaperGraph(0, result, 3);
    require(count == 3 && result[0] == 0 && result[1] == 1 && result[2] == 2,
            "limited-capacity BFS failed");
}

void testMaximumNodeCount() {
    testSetGraphSize(MAX_PAPERS);
    for (int i = 1; i < MAX_PAPERS; ++i) {
        require(testAddUndirectedEdge(0, i), "maximum graph edge add failed");
    }
    std::unique_ptr<int[]> result(new int[MAX_PAPERS]);
    const int count = bfsPaperGraph(0, result.get(), MAX_PAPERS);
    require(count == MAX_PAPERS, "maximum graph BFS count failed");
    for (int i = 0; i < MAX_PAPERS; ++i) {
        require(result[i] == i, "maximum graph BFS order failed");
    }
}

}

int main() {
    try {
        int passed = 0;
        runCase("queue initialization", testQueueInitialization, passed);
        runCase("queue full and wrap", testQueueFullAndWrap, passed);
        runCase("invalid start and capacity", testInvalidStartAndCapacity, passed);
        runCase("isolated node", testIsolatedNode, passed);
        runCase("cycle", testCycle, passed);
        runCase("connected components", testConnectedComponents, passed);
        runCase("limited capacity", testLimitedCapacity, passed);
        runCase("maximum node count", testMaximumNodeCount, passed);
        std::cout << "SUMMARY " << passed << " passed, 0 failed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
