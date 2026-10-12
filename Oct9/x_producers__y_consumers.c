
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>

// Command-line arguments
int N, NUM_ITEMS;
int NUM_PRODUCERS, NUM_CONSUMERS;

// Shared circular buffer
int *buffer;
int head = 0, tail = 0;
int count = 0;

// Shared counters
int next_item = 1;   // Next item to be produced
int items_read = 0;  // Total items consumed

pthread_mutex_t lock;
FILE *fp;

// --------------------------------------------------
// Producer function
// --------------------------------------------------
void* producer(void* arg) {
    while (1) {
        pthread_mutex_lock(&lock);

        // All items have already been assigned to producers
        if (next_item > NUM_ITEMS) {
            pthread_mutex_unlock(&lock);
            break;
        }

        // Insert an item only when the buffer has space
        if (count < N) {
            int item = next_item++;

            buffer[head] = item;
            head = (head + 1) % N;
            count++;

            pthread_mutex_unlock(&lock);
        } else {
            // Buffer is full: release the lock and busy-wait
            pthread_mutex_unlock(&lock);
        }
    }

    return NULL;
}

// --------------------------------------------------
// Consumer function
// --------------------------------------------------
void* consumer(void* arg) {
    while (1) {
        pthread_mutex_lock(&lock);

        // Stop after all items have been consumed
        if (items_read >= NUM_ITEMS) {
            pthread_mutex_unlock(&lock);
            break;
        }

        // Consume an item if the buffer is not empty
        if (count > 0) {
            int item = buffer[tail];

            tail = (tail + 1) % N;
            count--;
            items_read++;

            // Write one consumed item per line
            fprintf(fp, "%d\n", item);

            pthread_mutex_unlock(&lock);
        } else {
            // Buffer is empty: release the lock and busy-wait
            pthread_mutex_unlock(&lock);
        }
    }

    return NULL;
}

// --------------------------------------------------
// Main function
// --------------------------------------------------
int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr,
                "Usage: %s N NUM_ITEMS NUM_PRODUCERS NUM_CONSUMERS\n",
                argv[0]);
        return 1;
    }

    N = atoi(argv[1]);
    NUM_ITEMS = atoi(argv[2]);
    NUM_PRODUCERS = atoi(argv[3]);
    NUM_CONSUMERS = atoi(argv[4]);

    if (N <= 0 || NUM_ITEMS < 0 ||
        NUM_PRODUCERS <= 0 || NUM_CONSUMERS <= 0) {
        fprintf(stderr, "Invalid input values\n");
        return 1;
    }

    // Allocate the circular buffer
    buffer = malloc((size_t)N * sizeof(int));
    if (buffer == NULL) {
        perror("malloc");
        return 1;
    }

    // Output filename uses the total number of threads
    int total_threads = NUM_PRODUCERS + NUM_CONSUMERS;
    char filename[64];

    snprintf(filename, sizeof(filename),
             "output_%d", total_threads);

    fp = fopen(filename, "w");
    if (fp == NULL) {
        perror("fopen");
        free(buffer);
        return 1;
    }

    // Initialize the mutex
    int rc = pthread_mutex_init(&lock, NULL);
    if (rc != 0) {
        fprintf(stderr, "Mutex initialization failed: %d\n", rc);
        fclose(fp);
        free(buffer);
        return 1;
    }

    // Allocate thread ID arrays
    pthread_t *producers =
        malloc((size_t)NUM_PRODUCERS * sizeof(pthread_t));
    pthread_t *consumers =
        malloc((size_t)NUM_CONSUMERS * sizeof(pthread_t));

    if (producers == NULL || consumers == NULL) {
        perror("malloc");
        free(producers);
        free(consumers);
        pthread_mutex_destroy(&lock);
        fclose(fp);
        free(buffer);
        return 1;
    }

    // Start timing
    struct timeval start, end;
    gettimeofday(&start, NULL);

    // Create producer threads
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        rc = pthread_create(&producers[i], NULL, producer, NULL);

        if (rc != 0) {
            fprintf(stderr, "Producer creation failed: %d\n", rc);
            exit(EXIT_FAILURE);
        }
    }

    // Create consumer threads
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        rc = pthread_create(&consumers[i], NULL, consumer, NULL);

        if (rc != 0) {
            fprintf(stderr, "Consumer creation failed: %d\n", rc);
            exit(EXIT_FAILURE);
        }
    }

    // Wait for all producers to finish
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
    }

    // Wait for all consumers to finish
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_join(consumers[i], NULL);
    }

    // Stop timing
    gettimeofday(&end, NULL);

    long elapsed =
        (end.tv_sec - start.tv_sec) * 1000000L +
        (end.tv_usec - start.tv_usec);

    // Print consumed item count and elapsed microseconds
    printf("%d %ld\n", items_read, elapsed);

    // Clean up resources
    fclose(fp);
    free(producers);
    free(consumers);
    free(buffer);
    pthread_mutex_destroy(&lock);

    return 0;
}
