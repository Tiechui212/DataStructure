#include "graph_bfs.h"

#include "graph.h"

void initQueue(IndexQueue& queue) {
    queue.front = 0;
    queue.rear = 0;
    queue.size = 0;
}

bool isQueueEmpty(const IndexQueue& queue) {
    return queue.size == 0;
}

bool isQueueFull(const IndexQueue& queue) {
    return queue.size == MAX_PAPERS;
}

bool enqueue(IndexQueue& queue, int value) {
    if (queue.size < 0 || queue.size >= MAX_PAPERS || queue.rear < 0 ||
        queue.rear >= MAX_PAPERS) {
        return false;
    }
    queue.data[queue.rear] = value;
    queue.rear = (queue.rear + 1) % MAX_PAPERS;
    ++queue.size;
    return true;
}

bool dequeue(IndexQueue& queue, int& value) {
    if (queue.size <= 0 || queue.size > MAX_PAPERS || queue.front < 0 ||
        queue.front >= MAX_PAPERS) {
        return false;
    }
    value = queue.data[queue.front];
    queue.front = (queue.front + 1) % MAX_PAPERS;
    --queue.size;
    return true;
}

int bfsPaperGraph(int startIndex, int result[], int capacity) {
    if (g_papers.length < 0 || g_papers.length > MAX_PAPERS || startIndex < 0 ||
        startIndex >= g_papers.length || result == nullptr || capacity <= 0) {
        return 0;
    }

    bool visited[MAX_PAPERS] = {};
    IndexQueue queue;
    initQueue(queue);
    if (!enqueue(queue, startIndex)) {
        return 0;
    }
    visited[startIndex] = true;

    int count = 0;
    while (!isQueueEmpty(queue) && count < capacity) {
        int current = -1;
        if (!dequeue(queue, current)) {
            break;
        }
        result[count++] = current;

        int edgeIndex = firstGraphEdge(current);
        while (edgeIndex != -1) {
            const GraphEdge& edge = getGraphEdge(edgeIndex);
            if (edge.to >= 0 && edge.to < g_papers.length && !visited[edge.to]) {
                if (!enqueue(queue, edge.to)) {
                    return count;
                }
                visited[edge.to] = true;
            }
            edgeIndex = edge.next;
        }
    }
    return count;
}
