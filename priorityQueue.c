#include <stdio.h>
#include <stdlib.h>

#include "priorityQueue.h"

priorityQueue *createPriorityQueue(int initCapacity){
    if(initCapacity <= 0){
        return NULL;
    }
    
    priorityQueue *pq = malloc(sizeof(*pq));

    if(pq == NULL){
        return NULL;
    }

    pq->nodes = malloc(initCapacity * sizeof(heapNode));

    if(pq->nodes == NULL){
        free(pq);
        return NULL;
    }

    pq->size = 0;
    pq->capacity = initCapacity;

    return pq;
}

static void heapifyUp(priorityQueue *pq, int index){
    while(index > 0){
        int parent = (index - 1)/2;

        if(pq->nodes[index].priority > pq->nodes[parent].priority){
            return;
        }

        heapNode temp = pq->nodes[index];
        pq->nodes[index] = pq->nodes[parent];
        pq->nodes[parent] = temp;

        index = parent;
    }
}

static void heapifyDown(priorityQueue *pq, int index){
    
    while(1){
        int smallest = index;

        int left = 2 * index + 1;
        int right = 2 * index + 2;

        if(left < pq->size && pq->nodes[left].priority < pq->nodes[smallest].priority){
            smallest = left;
        }

        if(right < pq->size && pq->nodes[right].priority < pq->nodes[smallest].priority){
            smallest = right;
        }

        if(smallest == index){
            break;
        }

        heapNode temp = pq->nodes[smallest];
        pq->nodes[smallest] = pq->nodes[index];
        pq->nodes[index] = temp;

        index = smallest;
    }
    
}

int extractMin(priorityQueue *pq, heapNode *minNode){
    if(pq == NULL || minNode == NULL){
        return 0;
    }

    if(pq->size == 0){
        return 0;
    }

    if(pq->size == 1){
        *minNode = pq->nodes[0];
        pq->size--;
        return 1;
    }

    *minNode = pq->nodes[0];

    pq->nodes[0] = pq->nodes[pq->size - 1];
    pq->size--;

    heapifyDown(pq, 0);

    return 1;
}

static int resizePQ(priorityQueue *pq){
    int newCapacity = pq->size * 2;

    heapNode *new = realloc(pq->nodes, newCapacity * sizeof(heapNode));

    if(new == NULL){
        return 0;
    }

    pq->nodes = new;
    pq->capacity = newCapacity;

    return 1;
}

int insert(priorityQueue *pq, int vertex, int priority){
    // untuk 0 gagal, 1 sukses
    if(pq == NULL){
        return 0;
    }

    // cheak jika array heap sudah penuh
    if(pq->size == pq->capacity){
        if(!(resizePQ(pq))){
            return 0;
        }
    }

    // initiatlize data yang mau diinsert
    heapNode newNode;
    newNode.vertex = vertex;
    newNode.priority = priority;

    //insert ke heap
    pq->nodes[pq->size] = newNode;
    //increase nilai size untuk insert selanjutnya
    pq->size += 1;

    // untuk menjaga heap property
    heapifyUp(pq, pq->size - 1);

    return 1;
}

int isEmpty(priorityQueue *pq){
    if(pq == NULL){
        return 1;
    }

    if(pq->size == 0){
        return 1;
    }
    
    return 0;
}

void freePriorityQueue(priorityQueue *pq){
    if(pq == NULL){
        return;
    }

    free(pq->nodes);
    free(pq);
}