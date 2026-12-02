#include <stdio.h>
#include "priorityQueue.h"

int main(){
    // 1. Create Priority Queue
    priorityQueue *pq = createPriorityQueue(4);

    if(pq == NULL){
        printf("Failed to create Priority Queue\n");
        return 1;
    }

    printf("=== Priority Queue Test ===\n\n");

    // 2. Test isEmpty()
    printf("Initially empty: %s\n",
           isEmpty(pq) ? "Yes" : "No");

    // 3. Insert elements
    insert(pq, 10, 30);
    insert(pq, 20, 10);
    insert(pq, 15, 20);
    insert(pq, 5, 5);
    insert(pq, 25, 15);

    printf("Size: %d\n", pq->size);
    printf("Capacity: %d\n", pq->capacity);

    // 4. Extract elements
    printf("\nExtracting elements:\n");

    heapNode minNode;

    while(!isEmpty(pq)){
        if(extractMin(pq, &minNode)){
            printf("Vertex: %d | Priority: %d\n",
                   minNode.vertex, minNode.priority);
        }
    }

    // 5. Test empty queue
    printf("\nEmpty after extraction: %s\n",
           isEmpty(pq) ? "Yes" : "No");

    // 6. Test freeing memory
    freePriorityQueue(pq);

    printf("Priority Queue freed successfully.\n");

    return 0;
}