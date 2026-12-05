#include <assert.h>
#include <stdio.h>

#include "ordinary_dijkstra.h"

static void printPath(const int *path, int pathLength) {
    for (int i = 0; i < pathLength; i++) {
        printf("%d", path[i]);
        if (i + 1 < pathLength) {
            printf(" -> ");
        }
    }
    printf("\n");
}

int main(void) {

    Graph *graph = createGraph(6);
    assert(graph != NULL);

    addEdge(graph, 0, 1, 10);
    addEdge(graph, 0, 2, 3);
    addEdge(graph, 1, 2, 1);
    addEdge(graph, 1, 3, 2);
    addEdge(graph, 2, 3, 8);
    addEdge(graph, 2, 4, 2);
    addEdge(graph, 3, 4, 7);

    OrdinaryDijkstraResult *result = ordinaryDijkstra(graph, 0);
    assert(result != NULL);

    assert(result->dist[0] == 0);
    assert(result->dist[1] == 4);
    assert(result->dist[2] == 3);
    assert(result->dist[3] == 6);
    assert(result->dist[4] == 5);
    assert(result->dist[5] == ORDINARY_DIJKSTRA_INF);

    printf("Shortest travel times from vertex 0 (minutes):\n");
    for (int v = 0; v < result->numVertices; v++) {
        if (result->dist[v] == ORDINARY_DIJKSTRA_INF) {
            printf("To %d: unreachable\n", v);
        } else {
            printf("To %d: %d minutes\n", v, result->dist[v]);
        }
    }

    int path[6];
    int pathLength = reconstructOrdinaryDijkstraPath(result, 3, path, 6);
    assert(pathLength == 4);

    printf("\nShortest path from 0 to 3: ");
    printPath(path, pathLength);
    printf("Total travel time: %d minutes\n", result->dist[3]);

    assert(reconstructOrdinaryDijkstraPath(result, 5, path, 6) == 0);

    assert(ordinaryDijkstra(graph, 6) == NULL);

    printf("Finalized vertices: %d\n", result->visitedVertices);

    freeOrdinaryDijkstraResult(result);
    freeGraph(graph);

    printf("\nAll Ordinary Dijkstra tests passed.\n");
    return 0;
}
