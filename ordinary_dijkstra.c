#include <limits.h>
#include <stdlib.h>

#include "ordinary_dijkstra.h"
#include "priorityQueue.h"

OrdinaryDijkstraResult *ordinaryDijkstra(const Graph *graph, int source) {
    if (graph == NULL || graph->vertices == NULL || graph->numVertices <= 0) {
        return NULL;
    }

    const int n = graph->numVertices;
    if (source < 0 || source >= n) {
        return NULL;
    }

    for (int u = 0; u < n; u++) {
        for (const Node *edge = graph->vertices[u].head;
             edge != NULL;
             edge = edge->next) {
            if (edge->dest < 0 || edge->dest >= n || edge->weight < 0) {
                return NULL;
            }
        }
    }

    OrdinaryDijkstraResult *result = malloc(sizeof(*result));
    if (result == NULL) {
        return NULL;
    }

    result->numVertices = n;
    result->source = source;
    result->visitedVertices = 0;
    result->dist = malloc((size_t)n * sizeof(*result->dist));
    result->prev = malloc((size_t)n * sizeof(*result->prev));

    if (result->dist == NULL || result->prev == NULL) {
        freeOrdinaryDijkstraResult(result);
        return NULL;
    }

    for (int v = 0; v < n; v++) {
        result->dist[v] = ORDINARY_DIJKSTRA_INF;
        result->prev[v] = -1;
    }
    result->dist[source] = 0;

    priorityQueue *pq = createPriorityQueue(n);
    if (pq == NULL) {
        freeOrdinaryDijkstraResult(result);
        return NULL;
    }

    if (insert(pq, source, 0) != 1) {
        freePriorityQueue(pq);
        freeOrdinaryDijkstraResult(result);
        return NULL;
    }

    while (!isEmpty(pq)) {
        heapNode minNode;

        if (extractMin(pq, &minNode) != 1) {
            freePriorityQueue(pq);
            freeOrdinaryDijkstraResult(result);
            return NULL;
        }

        const int u = minNode.vertex;

        if (u < 0 || u >= n) {
            freePriorityQueue(pq);
            freeOrdinaryDijkstraResult(result);
            return NULL;
        }

        if (minNode.priority != result->dist[u]) {
            continue;
        }

        result->visitedVertices++;

        for (const Node *edge = graph->vertices[u].head;
             edge != NULL;
             edge = edge->next) {
            const int v = edge->dest;
            const int travelTime = edge->weight; 

            if (v < 0 || v >= n || travelTime < 0) {
                freePriorityQueue(pq);
                freeOrdinaryDijkstraResult(result);
                return NULL;
            }

            if (result->dist[u] > INT_MAX - travelTime) {
                continue;
            }

            const int newDistance = result->dist[u] + travelTime;

            if (newDistance < result->dist[v]) {
                result->dist[v] = newDistance;
                result->prev[v] = u;

                if (insert(pq, v, newDistance) != 1) {
                    freePriorityQueue(pq);
                    freeOrdinaryDijkstraResult(result);
                    return NULL;
                }
            }
        }
    }

    freePriorityQueue(pq);
    return result;
}

int reconstructOrdinaryDijkstraPath(
    const OrdinaryDijkstraResult *result,
    int destination,
    int *path,
    int pathCapacity
) {
    if (result == NULL || result->dist == NULL || result->prev == NULL ||
        path == NULL || pathCapacity <= 0 ||
        destination < 0 || destination >= result->numVertices) {
        return -1;
    }

    if (result->dist[destination] == ORDINARY_DIJKSTRA_INF) {
        return 0;
    }

    int count = 0;
    int current = destination;

    while (current != result->source) {
        if (count >= result->numVertices || count >= pathCapacity) {
            return -1;
        }

        path[count++] = current;
        current = result->prev[current];

        if (current < 0 || current >= result->numVertices) {
            return -1;
        }
    }

    if (count >= pathCapacity) {
        return -1;
    }
    path[count++] = result->source;

    for (int left = 0, right = count - 1; left < right; left++, right--) {
        int temp = path[left];
        path[left] = path[right];
        path[right] = temp;
    }

    return count;
}

void freeOrdinaryDijkstraResult(OrdinaryDijkstraResult *result) {
    if (result == NULL) {
        return;
    }

    free(result->dist);
    free(result->prev);
    free(result);
}
