#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

int N, NUM_ITEMS;
int NUM_PRODUCERS, NUM_CONSUMERS;

int *buffer;
int head = 0, tail = 0;
int count = 0;

int next_item = 1;
int items_read = 0;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_full = PTHREAD_COND_INITIALIZER;
pthread_cond_t cond_empty = PTHREAD_COND_INITIALIZER;
FILE *fp;

void *producer(void *arg) {
    (void)arg;
    while (1) {
        pthread_mutex_lock(&lock);

        while (count == N && next_item <= NUM_ITEMS) {
            pthread_cond_wait(&cond_full, &lock);
        }

        if (next_item > NUM_ITEMS) {
            pthread_cond_broadcast(&cond_empty);
            pthread_cond_broadcast(&cond_full);
            pthread_mutex_unlock(&lock);
            break;
        }

        int item = next_item++;
        buffer[head] = item;
        head = (head + 1) % N;
        count++;

        pthread_cond_signal(&cond_empty);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void *consumer(void *arg) {
    (void)arg;
    while (1) {
        pthread_mutex_lock(&lock);

        while (count == 0 && items_read < NUM_ITEMS) {
            pthread_cond_wait(&cond_empty, &lock);
        }

        if (items_read >= NUM_ITEMS) {
            pthread_cond_broadcast(&cond_empty);
            pthread_cond_broadcast(&cond_full);
            pthread_mutex_unlock(&lock);
            break;
        }

        int item = buffer[tail];
        tail = (tail + 1) % N;
        count--;
        items_read++;

        fprintf(fp, "%d\n", item);

        pthread_cond_signal(&cond_full);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <N> <NUM_ITEMS> <NUM_PRODUCERS> <NUM_CONSUMERS>\n",
                argv[0]);
        return 1;
    }

    N = atoi(argv[1]);
    NUM_ITEMS = atoi(argv[2]);
    NUM_PRODUCERS = atoi(argv[3]);
    NUM_CONSUMERS = atoi(argv[4]);

    if (N <= 0 || NUM_ITEMS < 0 || NUM_PRODUCERS <= 0 || NUM_CONSUMERS <= 0) {
        fprintf(stderr, "Invalid input values\n");
        return 1;
    }

    buffer = malloc((size_t)N * sizeof(int));
    if (!buffer) {
        perror("malloc");
        return 1;
    }

    int total_threads = NUM_PRODUCERS + NUM_CONSUMERS;
    char filename[64];
    snprintf(filename, sizeof(filename), "output_%d", total_threads);
    fp = fopen(filename, "w");
    if (!fp) {
        perror("fopen");
        free(buffer);
        return 1;
    }

    pthread_t *producers = malloc((size_t)NUM_PRODUCERS * sizeof(pthread_t));
    pthread_t *consumers = malloc((size_t)NUM_CONSUMERS * sizeof(pthread_t));
    if (!producers || !consumers) {
        perror("malloc");
        free(producers);
        free(consumers);
        fclose(fp);
        free(buffer);
        return 1;
    }

    struct timeval start, end;
    gettimeofday(&start, NULL);

    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_create(&producers[i], NULL, producer, NULL);
    }
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_create(&consumers[i], NULL, consumer, NULL);
    }

    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
    }
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_join(consumers[i], NULL);
    }

    gettimeofday(&end, NULL);
    long elapsed = (end.tv_sec - start.tv_sec) * 1000000L +
                   (end.tv_usec - start.tv_usec);
    printf("%d %ld\n", items_read, elapsed);

    fclose(fp);
    free(producers);
    free(consumers);
    free(buffer);
    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cond_full);
    pthread_cond_destroy(&cond_empty);
    return 0;
}
