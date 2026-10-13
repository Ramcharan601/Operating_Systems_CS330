#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>

// --- Shared Global Variables ---
int *a;                   // Shared buffer array
int N;                    // Max capacity of the buffer
int NUM_ITEMS;            // Total number of items to be produced
int t;                    // Total number of consumer threads
volatile int count = 0;   // Current number of items in the buffer (volatile for busy waiting)
FILE *fp;                 // Output file pointer
int over = 0;             // Total items successfully consumed across all threads
pthread_mutex_t lock;     // Mutex for critical section access
int head = 0, tail = 0;   // Buffer indices for producer (head) and consumer (tail)

// --- Bounded Wait Variables ---
// Array to track which threads are waiting to enter the critical section.
// Marked volatile to ensure changes are immediately visible across all threads.
volatile bool *waiting; 

// --- Producer Thread Function ---
void *prod(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        // Busy wait: Spin continuously while the buffer is full
        while (count == N);
        
        // --- Producer Critical Section ---
        pthread_mutex_lock(&lock);
        
        a[head] = i;              // Insert item into buffer
        head = (head + 1) % N;    // Move head pointer circularly
        count += 1;               // Increment available item count
        
        pthread_mutex_unlock(&lock);
        // --- End Producer Critical Section ---
    }
    return NULL;
}

// --- Consumer Thread Function ---
void *cons(void *arg) {
    int id = *((int*)arg);        // Extract thread ID (0 to t-1)
    int j;
    
    while (1) {
        // --- Bounded Wait: Entry Section ---
        waiting[id] = true;       // Announce intent to enter critical section
        int key = 1;
        
        // True busy waiting: Continuously attempt to acquire the lock without sleeping.
        // This mimics hardware compare_and_swap / test_and_set instructions.
        while (waiting[id] && key == 1) {
            if (pthread_mutex_trylock(&lock) == 0) {
                key = 0;          // Lock acquired successfully
            }
        }
        waiting[id] = false;      // No longer waiting, inside critical section
        
        // --- Consumer Critical Section ---
        
        // Condition 1: All items have been processed
        if (over >= NUM_ITEMS) {
            // Bounded Wait: Exit Section
            j = (id + 1) % t;     // Start scanning from the next thread
            while ((j != id) && !waiting[j]) {
                j = (j + 1) % t;  // Find the next thread that is waiting
            }
            
            // If no other threads are waiting, fully release the lock.
            // Otherwise, implicitly pass the lock by clearing their waiting flag.
            if (j == id) {
                pthread_mutex_unlock(&lock);
            } else {
                waiting[j] = false; 
            }
            break; // Exit the infinite loop
        } 
        
        // Condition 2: Buffer has items to consume
        else if (count > 0) {
            long long int val = a[tail];
            tail = (tail + 1) % N; // Move tail pointer circularly
            count--;               // Decrement available item count
            
            // Print thread ID and consumed value to maintain exact line count
            fprintf(fp, "Thread ID %d : %lld\n", id, val);
            over++;                // Increment total consumed count
            
            // Bounded Wait: Exit Section (Pass the turn)
            j = (id + 1) % t;
            while ((j != id) && !waiting[j]) {
                j = (j + 1) % t;
            }
            
            if (j == id) {
                pthread_mutex_unlock(&lock);
            } else {
                waiting[j] = false; // Handoff locked state to thread 'j'
            }
        } 
        
        // Condition 3: Buffer is empty, but production is not finished
        else {
            // CRITICAL FIX: Fully unlock the mutex so the producer can enter.
            // Passing the turn to another consumer here would cause a deadlock
            // because consumers would infinitely trade the lock while the buffer is empty.
            pthread_mutex_unlock(&lock);
        }
        // --- End Consumer Critical Section ---
    }
    return NULL;
}

// --- Main Function ---
int main(int argc, char* argv[]) {
    struct timeval tp_start, tp_end;
    
    if (argc != 4) {
        fprintf(stderr, "usage: ./a.out <N> <NUM_ITEMS> <t>\n");
        exit(1);
    }
    
    // Start execution timer
    gettimeofday(&tp_start, NULL);
    
    // Parse command line arguments
    N = atoi(argv[1]);
    NUM_ITEMS = atoi(argv[2]);
    t = atoi(argv[3]);

    // Format output filename based on thread count
    char out_file[256];
    snprintf(out_file, sizeof(out_file), "output_%d", t);
    
    fp = fopen(out_file, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error in creating file\n");
        exit(1);
    }
   
    // Allocate dynamic memory
    a = (int*)malloc(N * sizeof(int));
    waiting = (bool*)calloc(t, sizeof(bool)); // Initialize waiting array to false
    int *thread_ids = (int*)malloc(t * sizeof(int));

    pthread_t p, c[t];
    pthread_mutex_init(&lock, NULL);

    // Create single producer thread
    pthread_create(&p, NULL, prod, NULL);
    
    // Create 't' consumer threads, passing unique IDs (0 to t-1)
    for (int i = 0; i < t; i++) {
        thread_ids[i] = i; 
        pthread_create(&c[i], NULL, cons, &thread_ids[i]);
    }
    
    // Wait for all threads to complete
    pthread_join(p, NULL);
    for (int i = 0; i < t; i++) {
        pthread_join(c[i], NULL);
    }

    // Stop timer and calculate total microsecond difference
    gettimeofday(&tp_end, NULL);
    long time_diff = (tp_end.tv_sec * 1000000 + tp_end.tv_usec) - (tp_start.tv_sec * 1000000 + tp_start.tv_usec);
    
    // Exact requested output format: <count1> <time1>
    printf("%d %ld\n", over, time_diff);
           
    // Clean up resources
    free(a);
    free((void*)waiting); // Cast away volatile keyword for free()
    free(thread_ids);
    fclose(fp);
    
    return 0;
}