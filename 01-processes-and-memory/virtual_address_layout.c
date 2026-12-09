#include <stdio.h>
#include <stdlib.h>

int g = 6; /* Initialized global data segment */

int main(void) {
    int x = 3;
    int y = 0;
    int a[10];
    void *heap_ptr = malloc(10000);
    if (!heap_ptr) {
        perror("malloc");
        return 1;
    }

    printf("location of code : %p\n", (void *)(uintptr_t)main);
    printf("location of data : %p\n", (void *)&g);
    printf("location of heap : %p\n", heap_ptr);
    printf("location of stack: %p\n", (void *)&x);
    printf("location of stack: %p\n", (void *)&y);
    printf("location of stack: %p\n", (void *)a);

    free(heap_ptr);
    return 0;
}
