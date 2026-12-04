#ifndef ORDINARY_DIJKSTRA_H
#define ORDINARY_DIJKSTRA_H

#include <limits.h>
#include "graph.h"

#define ORDINARY_DIJKSTRA_INF INT_MAX

typedef struct {
    int numVertices;
    int source;
    int *dist; 
    int *prev; 
    int visitedVertices; 
} OrdinaryDijkstraResult;

OrdinaryDijkstraResult *ordinaryDijkstra(const Graph *graph, int source);

int reconstructOrdinaryDijkstraPath(
    const OrdinaryDijkstraResult *result,
    int destination,
    int *path,
    int pathCapacity
);

void freeOrdinaryDijkstraResult(OrdinaryDijkstraResult *result);

#endif
