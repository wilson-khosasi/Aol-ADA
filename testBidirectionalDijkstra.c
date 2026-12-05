#include "bidirectional_dijkstra.h"

#include <stdio.h>

static int checkPathAndTime(
    const BidirectionalDijkstraResult *result,
    const int *expectedPath,
    int expectedLength,
    int expectedTime
) {
    if (result->status != BD_DIJKSTRA_OK ||
        result->pathLength != expectedLength ||
        result->totalTime != expectedTime) {
        return 0;
    }

    for (int i = 0; i < expectedLength; ++i) {
        if (result->path[i] != expectedPath[i]) {
            return 0;
        }
    }
    return 1;
}

static int testFastestRoute(void) {
    Graph *graph = createGraph(6);
    if (graph == NULL) {
        return 0;
    }

    addEdge(graph, 0, 1, 7);
    addEdge(graph, 0, 2, 2);
    addEdge(graph, 2, 1, 1);
    addEdge(graph, 1, 3, 5);
    addEdge(graph, 2, 3, 8);
    addEdge(graph, 2, 4, 10);
    addEdge(graph, 3, 4, 2);
    addEdge(graph, 3, 5, 6);
    addEdge(graph, 4, 5, 3);

    const int expectedPath[] = {0, 2, 1, 3, 4, 5};
    BidirectionalDijkstraResult result = bidirectionalDijkstra(graph, 0, 5);
    int passed = checkPathAndTime(
        &result, expectedPath, 6, 13
    );

    printf("Test fastest route: %s\n", passed ? "PASS" : "FAIL");
    if (result.status == BD_DIJKSTRA_OK) {
        printf("Route: ");
        for (int i = 0; i < result.pathLength; ++i) {
            printf("%d%s", result.path[i],
                   (i + 1 < result.pathLength) ? " -> " : "\n");
        }
        printf("Total travel time: %d minutes\n", result.totalTime);
        printf("Finalized vertices: forward=%d, backward=%d\n",
               result.visitedForward, result.visitedBackward);
    }

    freeBidirectionalDijkstraResult(&result);
    freeGraph(graph);
    return passed;
}

static int testSourceEqualsTarget(void) {
    Graph *graph = createGraph(3);
    if (graph == NULL) {
        return 0;
    }

    BidirectionalDijkstraResult result = bidirectionalDijkstra(graph, 1, 1);
    int passed = result.status == BD_DIJKSTRA_OK &&
                 result.pathLength == 1 &&
                 result.path != NULL &&
                 result.path[0] == 1 &&
                 result.totalTime == 0;

    printf("Test source equals target: %s\n", passed ? "PASS" : "FAIL");
    freeBidirectionalDijkstraResult(&result);
    freeGraph(graph);
    return passed;
}

static int testUnreachableTarget(void) {
    Graph *graph = createGraph(4);
    if (graph == NULL) {
        return 0;
    }

    addEdge(graph, 0, 1, 4);
    addEdge(graph, 2, 3, 5);

    BidirectionalDijkstraResult result = bidirectionalDijkstra(graph, 0, 3);
    int passed = result.status == BD_DIJKSTRA_NO_PATH &&
                 result.path == NULL &&
                 result.pathLength == 0;

    printf("Test unreachable target: %s\n", passed ? "PASS" : "FAIL");
    freeBidirectionalDijkstraResult(&result);
    freeGraph(graph);
    return passed;
}

int main(void) {
    int passed = 0;
    int total = 3;

    passed += testFastestRoute();
    passed += testSourceEqualsTarget();
    passed += testUnreachableTarget();

    printf("\nSummary: %d/%d tests passed.\n", passed, total);
    return (passed == total) ? 0 : 1;
}
