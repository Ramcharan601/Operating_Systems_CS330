```c
#include <stdio.h>      // printf(), fprintf(), perror(), fopen(), fclose()
#include <stdlib.h>     // atoi(), calloc(), malloc(), free()
#include <pthread.h>    // pthread_create(), pthread_join(), mutex functions
#include <unistd.h>     // POSIX functions
#include <sys/time.h>   // gettimeofday(), struct timeval
#include <string.h>     // String functions

int N;                  // Size of the shared buffer
int NUM_ITEMS;          // Total number of items to produce
int NUM_THREADS;        // Number of consumer threads

int head = 0;            // Index where the producer inserts the next item
int tail = 0;            // Index from which consumers remove items
int count = 0;           // Number of items currently in the buffer

int *buffer;             // Shared circular buffer
int items_read = 0;      // Total number of items consumed

pthread_mutex_t *lock;   // Mutex to protect shared variables
FILE *fp;                // Output file pointer

// Producer thread: inserts items from 1 to NUM_ITEMS into the buffer
void* producer(void* arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {

        // Keep retrying until a free buffer slot is available
        while (1) {
            pthread_mutex_lock(lock);

            // Check whether the buffer has space
            if (count < N) {
                buffer[head] = i;       // Insert the item
                head = (head + 1) % N;  // Move head circularly
                count++;                // Update buffer occupancy

                pthread_mutex_unlock(lock);
                break;                  // Item inserted; produce next item
            }

            // Buffer is full: release mutex before busy-waiting
            pthread_mutex_unlock(lock);
        }
    }

    return NULL;
}

// Consumer thread: removes items from the buffer and writes them to the file
void* consumer(void* arg) {
    while (1) {
        pthread_mutex_lock(lock);

        // Stop when all items have been consumed
        if (items_read >= NUM_ITEMS) {
            pthread_mutex_unlock(lock);
            break;
        }

        // Consume an item only if the buffer is not empty
        if (count > 0) {
            int item = buffer[tail];    // Read the next item
            tail = (tail + 1) % N;      // Move tail circularly
            count--;                    // Decrease buffer occupancy
            items_read++;               // Record the consumed item

            fprintf(fp, "%d\n", item);  // Write item to output file
        }

        // If the buffer is empty, release mutex and retry (busy waiting)
        pthread_mutex_unlock(lock);
    }

    return NULL;
}

int main(int argc, char* argv[]) {
    // Validate the number of command-line arguments
    if (argc != 4) {
        fprintf(stderr, "Usage: %s N NUM_ITEMS NUM_THREADS\n", argv[0]);
        return 1;
    }

    // Read command-line arguments
    N = atoi(argv[1]);
    NUM_ITEMS = atoi(argv[2]);
    NUM_THREADS = atoi(argv[3]);

    // Validate input values
    if (N <= 0 || NUM_ITEMS < 0 || NUM_THREADS <= 0) {
        fprintf(stderr, "Invalid input values\n");
        return 1;
    }

    // Allocate and initialize the mutex
    lock = malloc(sizeof(pthread_mutex_t));
    if (lock == NULL) {
        perror("malloc");
        return 1;
    }

    int rc = pthread_mutex_init(lock, NULL);
    if (rc != 0) {
        fprintf(stderr, "Mutex initialization failed: %d\n", rc);
        free(lock);
        return 1;
    }

    // Allocate memory for the circular buffer
    buffer = calloc(N, sizeof(int));
    if (buffer == NULL) {
        perror("calloc");
        pthread_mutex_destroy(lock);
        free(lock);
        return 1;
    }

    // Create the output filename using the number of consumer threads
    char filename[64];
    snprintf(filename, sizeof(filename), "output_%d", NUM_THREADS);

    // Open the output file for writing
    fp = fopen(filename, "w");
    if (fp == NULL) {
        perror("fopen");
        free(buffer);
        pthread_mutex_destroy(lock);
        free(lock);
        return 1;
    }

    // Allocate storage for thread IDs
    pthread_t p;
    pthread_t *cons = malloc(NUM_THREADS * sizeof(pthread_t));

    if (cons == NULL) {
        perror("malloc");
        fclose(fp);
        free(buffer);
        pthread_mutex_destroy(lock);
        free(lock);
        return 1;
    }

    // Start measuring execution time
    struct timeval tp_start, tp_end;
    gettimeofday(&tp_start, NULL);

    // Create the producer thread
    rc = pthread_create(&p, NULL, producer, NULL);
    if (rc != 0) {
        fprintf(stderr, "Producer creation failed: %d\n", rc);
        free(cons);
        fclose(fp);
        free(buffer);
        pthread_mutex_destroy(lock);
        free(lock);
        return 1;
    }

    // Create consumer threads and count successful creations
    int created = 0;

    for (int i = 0; i < NUM_THREADS; i++) {
        rc = pthread_create(&cons[i], NULL, consumer, NULL);

        if (rc != 0) {
            fprintf(stderr, "Consumer creation failed: %d\n", rc);
            break;
        }

        created++;
    }

    // Wait for the producer to finish producing all items
    pthread_join(p, NULL);

    // Wait for all successfully created consumers to finish
    for (int i = 0; i < created; i++) {
        pthread_join(cons[i], NULL);
    }

    // Stop measuring execution time
    gettimeofday(&tp_end, NULL);

    // Calculate elapsed time in microseconds
    long elapsed =
        (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
        (tp_end.tv_usec - tp_start.tv_usec);

    // Print the number of consumed items and elapsed time
    printf("%d %ld\n", items_read, elapsed);

    // Release resources
    fclose(fp);
    free(cons);
    free(buffer);
    pthread_mutex_destroy(lock);
    free(lock);

    return 0;
}
```