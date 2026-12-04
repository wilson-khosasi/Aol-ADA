#include "bidirectional_dijkstra.h"
#include "priorityQueue.h"

#include <limits.h>
#include <stdlib.h>

#define BD_INFINITY INT_MAX

static int cleanQueueTop(
    priorityQueue *pq,
    const int *distance,
    const unsigned char *settled,
    int numVertices
) {
    if (pq == NULL || distance == NULL || settled == NULL) {
        return -1;
    }

    while (!isEmpty(pq)) {
        if (pq->nodes == NULL || pq->size <= 0) {
            return -1;
        }

        heapNode top = pq->nodes[0];

        if (top.vertex >= 0 && top.vertex < numVertices &&
            !settled[top.vertex] &&
            top.priority == distance[top.vertex]) {
            return 1;
        }

        heapNode discarded;
        if (extractMin(pq, &discarded) != 1) {
            return -1;
        }
    }

    return 0;
}

static int safeAddTwo(int a, int b, int *sum) {
    if (a >= BD_INFINITY || b >= BD_INFINITY || sum == NULL) {
        return 0;
    }

    long long value = (long long)a + (long long)b;
    if (value >= BD_INFINITY) {
        return 0;
    }

    *sum = (int)value;
    return 1;
}

static int safeAddThree(int a, int b, int c, int *sum) {
    int partial;
    if (!safeAddTwo(a, b, &partial)) {
        return 0;
    }
    return safeAddTwo(partial, c, sum);
}

static void considerRoute(
    int leftVertex,
    int rightVertex,
    int candidateTime,
    int *bestTime,
    int *meetingLeft,
    int *meetingRight
) {
    if (candidateTime < *bestTime) {
        *bestTime = candidateTime;
        *meetingLeft = leftVertex;
        *meetingRight = rightVertex;
    }
}

static int buildPath(
    int numVertices,
    int source,
    int target,
    int meetingLeft,
    int meetingRight,
    const int *parentForward,
    const int *parentBackward,
    int **pathOut,
    int *pathLengthOut
) {
    if (numVertices <= 0 || pathOut == NULL || pathLengthOut == NULL) {
        return 0;
    }

    int *leftReverse = malloc((size_t)numVertices * sizeof(int));
    int *path = malloc(((size_t)numVertices * 2U + 1U) * sizeof(int));
    if (leftReverse == NULL || path == NULL) {
        free(leftReverse);
        free(path);
        return 0;
    }

    int leftCount = 0;
    int current = meetingLeft;
    while (current != -1 && leftCount < numVertices) {
        if (current < 0 || current >= numVertices) {
            free(leftReverse);
            free(path);
            return 0;
        }

        leftReverse[leftCount++] = current;
        if (current == source) {
            break;
        }
        current = parentForward[current];
    }

    if (leftCount == 0 || leftReverse[leftCount - 1] != source) {
        free(leftReverse);
        free(path);
        return 0;
    }

    int pathLength = 0;
    for (int i = leftCount - 1; i >= 0; --i) {
        path[pathLength++] = leftReverse[i];
    }

    current = meetingRight;
    if (meetingLeft == meetingRight) {
        current = parentBackward[current];
    }

    int backwardSteps = 0;
    while (current != -1 && backwardSteps < numVertices) {
        if (current < 0 || current >= numVertices ||
            pathLength >= (2 * numVertices + 1)) {
            free(leftReverse);
            free(path);
            return 0;
        }

        path[pathLength++] = current;
        ++backwardSteps;
        if (current == target) {
            break;
        }
        current = parentBackward[current];
    }

    free(leftReverse);

    if (pathLength == 0 || path[pathLength - 1] != target) {
        free(path);
        return 0;
    }

    *pathOut = path;
    *pathLengthOut = pathLength;
    return 1;
}

static BidirectionalDijkstraResult makeResult(BidirectionalDijkstraStatus status) {
    BidirectionalDijkstraResult result;
    result.path = NULL;
    result.pathLength = 0;
    result.totalTime = -1;
    result.visitedForward = 0;
    result.visitedBackward = 0;
    result.status = status;
    return result;
}

BidirectionalDijkstraResult bidirectionalDijkstra(
    const Graph *graph,
    int source,
    int target
) {
    if (graph == NULL || graph->vertices == NULL || graph->numVertices <= 0 ||
        source < 0 || source >= graph->numVertices ||
        target < 0 || target >= graph->numVertices) {
        return makeResult(BD_DIJKSTRA_INVALID_INPUT);
    }

    for (int u = 0; u < graph->numVertices; ++u) {
        for (const Node *edge = graph->vertices[u].head;
             edge != NULL;
             edge = edge->next) {
            if (edge->dest < 0 || edge->dest >= graph->numVertices ||
                edge->weight < 0) {
                return makeResult(BD_DIJKSTRA_INVALID_INPUT);
            }
        }
    }

    if (source == target) {
        BidirectionalDijkstraResult result = makeResult(BD_DIJKSTRA_OK);
        result.path = malloc(sizeof(int));
        if (result.path == NULL) {
            result.status = BD_DIJKSTRA_OUT_OF_MEMORY;
            return result;
        }
        result.path[0] = source;
        result.pathLength = 1;
        result.totalTime = 0;
        return result;
    }

    const int n = graph->numVertices;
    int *distForward = malloc((size_t)n * sizeof(int));
    int *distBackward = malloc((size_t)n * sizeof(int));
    int *parentForward = malloc((size_t)n * sizeof(int));
    int *parentBackward = malloc((size_t)n * sizeof(int));
    unsigned char *settledForward = calloc((size_t)n, sizeof(unsigned char));
    unsigned char *settledBackward = calloc((size_t)n, sizeof(unsigned char));

    if (distForward == NULL || distBackward == NULL ||
        parentForward == NULL || parentBackward == NULL ||
        settledForward == NULL || settledBackward == NULL) {
        free(distForward);
        free(distBackward);
        free(parentForward);
        free(parentBackward);
        free(settledForward);
        free(settledBackward);
        return makeResult(BD_DIJKSTRA_OUT_OF_MEMORY);
    }

    for (int i = 0; i < n; ++i) {
        distForward[i] = BD_INFINITY;
        distBackward[i] = BD_INFINITY;
        parentForward[i] = -1;
        parentBackward[i] = -1;
    }

    int initialCapacity = (n < 16) ? 16 : n;
    priorityQueue *pqForward = createPriorityQueue(initialCapacity);
    priorityQueue *pqBackward = createPriorityQueue(initialCapacity);

    if (pqForward == NULL || pqBackward == NULL) {
        if (pqForward != NULL) {
            freePriorityQueue(pqForward);
        }
        if (pqBackward != NULL) {
            freePriorityQueue(pqBackward);
        }
        free(distForward);
        free(distBackward);
        free(parentForward);
        free(parentBackward);
        free(settledForward);
        free(settledBackward);
        return makeResult(BD_DIJKSTRA_OUT_OF_MEMORY);
    }

    distForward[source] = 0;
    distBackward[target] = 0;

    if (insert(pqForward, source, 0) != 1 ||
        insert(pqBackward, target, 0) != 1) {
        freePriorityQueue(pqForward);
        freePriorityQueue(pqBackward);
        free(distForward);
        free(distBackward);
        free(parentForward);
        free(parentBackward);
        free(settledForward);
        free(settledBackward);
        return makeResult(BD_DIJKSTRA_PRIORITY_QUEUE_ERROR);
    }

    int bestTime = BD_INFINITY;
    int meetingLeft = -1;
    int meetingRight = -1;
    int queueError = 0;

    while (1) {
        int forwardHasItem = cleanQueueTop(
            pqForward, distForward, settledForward, n
        );
        int backwardHasItem = cleanQueueTop(
            pqBackward, distBackward, settledBackward, n
        );

        if (forwardHasItem < 0 || backwardHasItem < 0) {
            queueError = 1;
            break;
        }

        if (forwardHasItem == 0 || backwardHasItem == 0) {
            break;
        }

        int minForward = pqForward->nodes[0].priority;
        int minBackward = pqBackward->nodes[0].priority;

        if ((long long)minForward + (long long)minBackward >= bestTime) {
            break;
        }

        if (minForward <= minBackward) {
            heapNode currentNode;
            if (extractMin(pqForward, &currentNode) != 1) {
                queueError = 1;
                break;
            }

            int u = currentNode.vertex;
            if (u < 0 || u >= n || settledForward[u] ||
                currentNode.priority != distForward[u]) {
                continue;
            }

            settledForward[u] = 1;

            if (distBackward[u] < BD_INFINITY) {
                int candidate;
                if (safeAddTwo(distForward[u], distBackward[u], &candidate)) {
                    considerRoute(u, u, candidate, &bestTime,
                                  &meetingLeft, &meetingRight);
                }
            }

            for (Node *edge = graph->vertices[u].head;
                 edge != NULL; edge = edge->next) {
                int v = edge->dest;
                int weight = edge->weight;

                if (v < 0 || v >= n || weight < 0) {
                    queueError = 1;
                    break;
                }

                if (distBackward[v] < BD_INFINITY) {
                    int candidate;
                    if (safeAddThree(distForward[u], weight,
                                     distBackward[v], &candidate)) {
                        considerRoute(u, v, candidate, &bestTime,
                                      &meetingLeft, &meetingRight);
                    }
                }

                long long tentative = (long long)distForward[u] + weight;
                if (!settledForward[v] && tentative < distForward[v] &&
                    tentative < BD_INFINITY) {
                    distForward[v] = (int)tentative;
                    parentForward[v] = u;

                    if (insert(pqForward, v, distForward[v]) != 1) {
                        queueError = 1;
                        break;
                    }

                    if (distBackward[v] < BD_INFINITY) {
                        int candidate;
                        if (safeAddTwo(distForward[v], distBackward[v],
                                       &candidate)) {
                            considerRoute(v, v, candidate, &bestTime,
                                          &meetingLeft, &meetingRight);
                        }
                    }
                }
            }

            if (queueError) {
                break;
            }
        } else {
            heapNode currentNode;
            if (extractMin(pqBackward, &currentNode) != 1) {
                queueError = 1;
                break;
            }

            int u = currentNode.vertex;
            if (u < 0 || u >= n || settledBackward[u] ||
                currentNode.priority != distBackward[u]) {
                continue;
            }

            settledBackward[u] = 1;

            if (distForward[u] < BD_INFINITY) {
                int candidate;
                if (safeAddTwo(distForward[u], distBackward[u], &candidate)) {
                    considerRoute(u, u, candidate, &bestTime,
                                  &meetingLeft, &meetingRight);
                }
            }

            for (Node *edge = graph->vertices[u].head;
                 edge != NULL; edge = edge->next) {
                int v = edge->dest;
                int weight = edge->weight;

                if (v < 0 || v >= n || weight < 0) {
                    queueError = 1;
                    break;
                }

                if (distForward[v] < BD_INFINITY) {
                    int candidate;
                    if (safeAddThree(distForward[v], weight,
                                     distBackward[u], &candidate)) {
                        considerRoute(v, u, candidate, &bestTime,
                                      &meetingLeft, &meetingRight);
                    }
                }

                long long tentative = (long long)distBackward[u] + weight;
                if (!settledBackward[v] && tentative < distBackward[v] &&
                    tentative < BD_INFINITY) {
                    distBackward[v] = (int)tentative;
                    parentBackward[v] = u;

                    if (insert(pqBackward, v, distBackward[v]) != 1) {
                        queueError = 1;
                        break;
                    }

                    if (distForward[v] < BD_INFINITY) {
                        int candidate;
                        if (safeAddTwo(distForward[v], distBackward[v],
                                       &candidate)) {
                            considerRoute(v, v, candidate, &bestTime,
                                          &meetingLeft, &meetingRight);
                        }
                    }
                }
            }

            if (queueError) {
                break;
            }
        }
    }

    BidirectionalDijkstraResult result = makeResult(BD_DIJKSTRA_NO_PATH);
    for (int i = 0; i < n; ++i) {
        result.visitedForward += settledForward[i] ? 1 : 0;
        result.visitedBackward += settledBackward[i] ? 1 : 0;
    }

    if (queueError) {
        result.status = BD_DIJKSTRA_PRIORITY_QUEUE_ERROR;
    } else if (bestTime < BD_INFINITY && meetingLeft != -1 &&
               meetingRight != -1) {
        if (buildPath(n, source, target, meetingLeft, meetingRight,
                      parentForward, parentBackward,
                      &result.path, &result.pathLength)) {
            result.totalTime = bestTime;
            result.status = BD_DIJKSTRA_OK;
        } else {
            result.status = BD_DIJKSTRA_OUT_OF_MEMORY;
        }
    }

    freePriorityQueue(pqForward);
    freePriorityQueue(pqBackward);
    free(distForward);
    free(distBackward);
    free(parentForward);
    free(parentBackward);
    free(settledForward);
    free(settledBackward);

    return result;
}

void freeBidirectionalDijkstraResult(BidirectionalDijkstraResult *result) {
    if (result == NULL) {
        return;
    }

    free(result->path);
    result->path = NULL;
    result->pathLength = 0;
}
