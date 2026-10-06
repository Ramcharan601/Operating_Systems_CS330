#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <stdbool.h> // ADDED: Required to use 'bool', 'true', and 'false' in C

int *p;
int n;

// ADDED 'volatile': This is strictly required for Peterson's algorithm.
// It forces the compiler to fetch these variables from main memory every time,
// preventing it from optimizing the while-loop into an infinite loop.
volatile bool flag[2] = {false, false};
volatile int turn;

void* work(void *arg)
{
    int i;
    int id = *(int*) arg;
    int other = 1 - id;
   
    // Loop 'n' times, incrementing the shared counter
    for (i = 0; i < n; i++) {
        // --- PETERSON'S ALGORITHM: ENTRY SECTION ---
        flag[id] = true;  // 1. Indicate this thread wants to enter the critical section
        turn = other;     // 2. Politely give priority to the other thread
        
        // NOTE ON MODERN CPUs: Out-of-order execution on modern hardware means
        // the CPU might check the while loop *before* actually saving 'turn' to memory.
        // If your code calculates the wrong final value, uncomment the memory barrier below:
         __sync_synchronize(); 
        
        // Busy-wait until it is our turn, OR the other thread doesn't want to enter
        while(turn == other && flag[other]);
        
        // --- CRITICAL SECTION ---
        *p = *p + 1;
        
        // --- PETERSON'S ALGORITHM: EXIT SECTION ---
        flag[id] = false; // Indicate this thread has finished the critical section
    }
   
    return NULL;
}

int main(int argc, char *argv[])
{
    struct timeval tp_start, tp_end;

    // ERROR HANDLING: Ensure correct command line usage
    if (argc != 2) {
        fprintf(stderr, "usage: ./a.out <value>\n");
        exit(EXIT_FAILURE);
    }
    
    n = atoi(argv[1]);
    
    // ERROR HANDLING: Ensure 'n' is a valid positive number
    if (n <= 0) {
        fprintf(stderr, "Error: <value> must be a positive integer.\n");
        exit(EXIT_FAILURE);
    }

    p = (int*)malloc(sizeof(int));
    
    // ERROR HANDLING: Check if malloc successfully allocated memory
    if (p == NULL) {
        perror("Error allocating memory for p");
        exit(EXIT_FAILURE);
    }
    
    printf("(%d) address pointed to by p: %p\n", getpid(), p);
    *p = 0;
    
    pthread_t p1, p2;
    int x = 0;
    int y = 1;

    gettimeofday(&tp_start, NULL);
    
    // ERROR HANDLING: Check if threads are created successfully
    if (pthread_create(&p1, NULL, work, &x) != 0) {
        perror("Failed to create thread 1");
        free(p);
        exit(EXIT_FAILURE);
    }
    if (pthread_create(&p2, NULL, work, &y) != 0) {
        perror("Failed to create thread 2");
        free(p);
        exit(EXIT_FAILURE);
    }
    
    // ERROR HANDLING: Check if threads join successfully
    if (pthread_join(p1, NULL) != 0) {
        perror("Failed to join thread 1");
        exit(EXIT_FAILURE);
    }
    if (pthread_join(p2, NULL) != 0) {
        perror("Failed to join thread 2");
        exit(EXIT_FAILURE);
    }
    
    gettimeofday(&tp_end, NULL);
   
    printf("Final value : %d, Time: %ld microseconds\n", *p, tp_end.tv_sec*1000000 + tp_end.tv_usec - (tp_start.tv_sec*1000000 + tp_start.tv_usec));

    // ERROR HANDLING: Free the allocated memory to prevent memory leaks
    free(p);

    return 0;
}