#include <stdio.h>

#include "priorityQueue.h"


int main(){
    priorityQueue *pq = createPriorityQueue(4);

    if(pq == NULL){
        printf("Failed to create Priority Queue\n");
        return 1;
    }

    // Insert some elements
    insert(pq, 10, 30);
    insert(pq, 20, 10);
    insert(pq, 15, 20);
    insert(pq, 5, 5);
    insert(pq, 25, 15);
    printf("Size: %d\n", pq->size);
    printf("Capacity: %d\n", pq->capacity);

    heapNode minNode;

    while(extractMin(pq, &minNode)){
        printf("Vertex: %d \n Priority: %d\n", minNode.vertex, minNode.priority);
    }

    
}