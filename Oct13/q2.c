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
pthread_cond_t cond_full;
pthread_cond_t cond_empty;
FILE *fp;

// --------------------------------------------------
// Producer function
// --------------------------------------------------
void* producer(void* arg) {
    while (1) {
        pthread_mutex_lock(&lock);

        // Check if all items have already been produced
        if (next_item > NUM_ITEMS) {
            // Broadcast to wake up any sleeping threads before exiting
            pthread_cond_broadcast(&cond_empty);
            pthread_cond_broadcast(&cond_full);
            pthread_mutex_unlock(&lock);
            break;
        }

        // Wait while the buffer is full
        while (count == N && next_item <= NUM_ITEMS) {
            pthread_cond_wait(&cond_full, &lock);
        }

        // Re-check exit condition after waking up, as another producer
        // might have taken the last required item while this thread slept
        if (next_item > NUM_ITEMS) {
            pthread_cond_broadcast(&cond_empty);
            pthread_cond_broadcast(&cond_full);
            pthread_mutex_unlock(&lock);
            break;
        }

        // Produce an item
        int item = next_item++;
        buffer[head] = item;
        head = (head + 1) % N;
        count++;

        // Signal a consumer that the buffer is no longer empty
        pthread_cond_signal(&cond_empty);
        
        pthread_mutex_unlock(&lock);
    }

    return NULL;
}

// --------------------------------------------------
// Consumer function
// --------------------------------------------------
void* consumer(void* arg) {
    while (1) {
        pthread_mutex_lock(&lock);

        // Wait while the buffer is empty AND there are still items left to read
        while (count == 0 && items_read < NUM_ITEMS) {
            pthread_cond_wait(&cond_empty, &lock);
        }

        // Stop if all items have been consumed
        if (items_read >= NUM_ITEMS) {
            // Broadcast to wake up any remaining sleeping consumers
            pthread_cond_broadcast(&cond_empty);
            pthread_mutex_unlock(&lock);
            break;
        }

        // Consume an item
        int item = buffer[tail];
        tail = (tail + 1) % N;
        count--;
        items_read++;

        // Write one consumed item per line
        fprintf(fp, "%d\n", item);

        // Signal a producer that the buffer is no longer full
        pthread_cond_signal(&cond_full);
        
        pthread_mutex_unlock(&lock);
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

    // Initialize synchronization primitives
    int rc = pthread_mutex_init(&lock, NULL);
    if (rc != 0) {
        fprintf(stderr, "Mutex initialization failed: %d\n", rc);
        fclose(fp);
        free(buffer);
        return 1;
    }
    
    pthread_cond_init(&cond_full, NULL);
    pthread_cond_init(&cond_empty, NULL);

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
        pthread_cond_destroy(&cond_full);
        pthread_cond_destroy(&cond_empty);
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
    pthread_cond_destroy(&cond_full);
    pthread_cond_destroy(&cond_empty);

    return 0;
}