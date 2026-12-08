#pragma once

#include "paper.h"

struct IndexQueue {
    int data[MAX_PAPERS];
    int front;
    int rear;
    int size;
};

void initQueue(IndexQueue& queue);
bool isQueueEmpty(const IndexQueue& queue);
bool isQueueFull(const IndexQueue& queue);
bool enqueue(IndexQueue& queue, int value);
bool dequeue(IndexQueue& queue, int& value);
int bfsPaperGraph(int startIndex, int result[], int capacity);
