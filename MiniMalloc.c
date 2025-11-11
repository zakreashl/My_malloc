#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>

const size_t HEAP_SIZE = 1000;

unsigned char heap[HEAP_SIZE] = {0};
unsigned char* brkptr = heap;

typedef struct _chunkmetadata_t {
    size_t size; // size of the user info
    bool isUsed; // if it is in use or not
    struct _chunkmetadata_t* next; // next chunk
    struct _chunkmetadata_t* prev; // prev chunk
} chunkmetadata_t;

chunkmetadata_t* heap_head = NULL;

void* my_sbrk(size_t size) {
    if(brkptr + size > heap + HEAP_SIZE) { // if the heap size overflows
        fprintf(stderr, "Heap ran out of space\n"); // log an error
        return (void*) -1; // and leave
    }

    void* oldptr = brkptr; // else save the old ptr
    brkptr += size; // make the new ptr
    return oldptr; // and return the old ptr that points to the start of the metadata
}


void* my_malloc(size_t size) {
    chunkmetadata_t* curr = heap_head;
    chunkmetadata_t* last = NULL;

    while(curr != NULL) { // while we are still inside of the heap
        if (!curr->isUsed && curr->size >= size) { // if the chunk is viable for what we want
            curr->isUsed = true; // we mark the chunk as used
            return (char*)curr + sizeof(chunkmetadata_t); // and return the ptr
        }
        // if not

        last = curr; // set the last chunk to the curr chunk
        curr = curr->next; // and update curr chunk
    }


    //printf("%d : %d : %d\n", (void*)curr < (void*)brkptr, !curr->isUsed, curr->size >= size);
    //printf("%d\n", curr->isUsed);

    size_t totalSize = size + sizeof(chunkmetadata_t); // calculate the total size of the chunk
    chunkmetadata_t* newChunk = (chunkmetadata_t*) my_sbrk(totalSize); // allocate that size and get the pointer to the start of it

    if(newChunk == (void*)-1) { // if the pointer is void
        fprintf(stderr, "Heap rand out of space\n"); // we log an error
        return NULL; // and leave
    }
    
    newChunk->size = size; // if not we set size
    newChunk->isUsed = true; // and set it as used
    newChunk->next = NULL; // this chunk is at the end of the heap so it has no next
    newChunk->prev = last; // but it's prev is the chunk behind us

    if(last) { // if the last ptr is not null
        last->next = newChunk; // the prev chunk's next chunk is this chunk
    } else { // if it is then this is the first chunk
        heap_head = (chunkmetadata_t*)&heap[0]; // update heap_head 🤷
    }

    return (char*)newChunk + sizeof(chunkmetadata_t); // and return the pointer starting at the user data not metadata
}

void my_free(void* ptr) {
    if(ptr > (void*)brkptr) return; // if ptr is outside of heap we dont do nuthing
    chunkmetadata_t* metaptr = ptr - sizeof(chunkmetadata_t); // ptr is a pointer to the user data not meta so we move it so it points to the user data
    metaptr->isUsed = false; // then set isUsed to false
}

void display_heap() { // yea
    for(size_t i = 0; i < brkptr - heap + 10; i++) {
        printf("%p : %08X", &heap[i], heap[i]);
        if(brkptr == &heap[i]) printf(" < brkptr");
        printf("\n");
    }
}


int main() {
    // test made by claude®

    printf("=== Test 1: Basic allocation ===\n");
    int* numptr1 = (int*) my_malloc(sizeof(int));
    int* numptr2 = (int*) my_malloc(sizeof(int));
    int* numptr3 = (int*) my_malloc(sizeof(int));

    *numptr1 = 111;
    *numptr2 = 222;
    *numptr3 = 333;

    printf("Allocated 3 ints: %d, %d, %d\n", *numptr1, *numptr2, *numptr3);
    display_heap();

    printf("\n=== Test 2: Free middle chunk ===\n");
    my_free(numptr2);
    printf("Freed numptr2\n");
    display_heap();

    printf("\n=== Test 3: Reuse freed chunk ===\n");
    int* numptr4 = (int*) my_malloc(sizeof(int));
    *numptr4 = 444;
    printf("Allocated numptr4 (should reuse freed space): %d\n", *numptr4);
    printf("numptr2 address: %p, numptr4 address: %p (should be same)\n", numptr2, numptr4);
    display_heap();

    printf("\n=== Test 4: Free first and last ===\n");
    my_free(numptr1);
    my_free(numptr3);
    printf("Freed numptr1 and numptr3\n");
    display_heap();

    printf("\n=== Test 5: Allocate different sizes ===\n");
    char* charptr = (char*) my_malloc(sizeof(char));
    long* longptr = (long*) my_malloc(sizeof(long));
    *charptr = 'A';
    *longptr = 999999;
    printf("Allocated char: %c, long: %ld\n", *charptr, *longptr);
    display_heap();

    printf("\n=== Test 6: Many small allocations ===\n");
    for(int i = 0; i < 5; i++) {
        int* temp = (int*) my_malloc(sizeof(int));
        *temp = i * 10;
        printf("Allocated temp[%d] = %d\n", i, *temp);
    }
    display_heap();

    return 0;
}