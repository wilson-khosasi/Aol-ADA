#ifndef BIDIRECTIONAL_DIJKSTRA_H
#define BIDIRECTIONAL_DIJKSTRA_H

#include "graph.h"

typedef enum {
    BD_DIJKSTRA_OK = 0,
    BD_DIJKSTRA_NO_PATH,
    BD_DIJKSTRA_INVALID_INPUT,
    BD_DIJKSTRA_OUT_OF_MEMORY,
    BD_DIJKSTRA_PRIORITY_QUEUE_ERROR
} BidirectionalDijkstraStatus;

typedef struct {
    int *path;
    int pathLength;
    int totalTime;
    int visitedForward;
    int visitedBackward;
    BidirectionalDijkstraStatus status;
} BidirectionalDijkstraResult;

BidirectionalDijkstraResult bidirectionalDijkstra(
    const Graph *graph,
    int source,
    int target
);

void freeBidirectionalDijkstraResult(BidirectionalDijkstraResult *result);

#endif
