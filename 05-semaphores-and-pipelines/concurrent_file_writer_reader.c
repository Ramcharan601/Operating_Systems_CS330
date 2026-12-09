#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t x = PTHREAD_COND_INITIALIZER;

long long sum = 0;
long long head_sum = 0;
long long tail_sum = 0;

int head, tail, NUM_WRITERS, NUM_READERS, seed, range, NUM_ITEMS;

FILE *readptr;
FILE *writeptr;

int items_written = 0;
int items_read = 0;

struct timeval start;

void *writes(void *arg) {
    (void)arg;
    while (1) {
        pthread_mutex_lock(&lock);
        if (items_written >= NUM_ITEMS) {
            pthread_cond_broadcast(&x);
            pthread_mutex_unlock(&lock);
            break;
        }

        int item = (range > 1) ? (rand() % (range - 1) + 1) : 0;
        int written = (items_written == NUM_ITEMS - 1)
                          ? fprintf(writeptr, "%d", item)
                          : fprintf(writeptr, "%d\n", item);
        if (written < 0) {
            perror("fprintf");
            pthread_mutex_unlock(&lock);
            exit(EXIT_FAILURE);
        }

        items_written++;
        if (fflush(writeptr) == EOF) {
            perror("fflush");
            pthread_mutex_unlock(&lock);
            exit(EXIT_FAILURE);
        }

        pthread_cond_signal(&x);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void *reads(void *arg) {
    (void)arg;
    while (1) {
        pthread_mutex_lock(&lock);

        while (items_read >= items_written && items_read < NUM_ITEMS) {
            pthread_cond_wait(&x, &lock);
        }

        if (items_read >= NUM_ITEMS) {
            pthread_cond_broadcast(&x);
            pthread_mutex_unlock(&lock);
            break;
        }

        size_t size = 0;
        char *lineptr = NULL;
        ssize_t len = getline(&lineptr, &size, readptr);
        if (len == -1) {
            if (ferror(readptr)) perror("getline");
            else fprintf(stderr, "Unexpected EOF while reading file\n");
            free(lineptr);
            pthread_mutex_unlock(&lock);
            exit(EXIT_FAILURE);
        }

        int item = atoi(lineptr);
        free(lineptr);
        items_read++;

        if (items_read <= head) {
            head_sum += item;
            if (items_read == head) {
                struct timeval end_head;
                gettimeofday(&end_head, NULL);
                long long elapsed = (end_head.tv_sec - start.tv_sec) * 1000000LL +
                                    (end_head.tv_usec - start.tv_usec);
                printf("%lld %lld\n", head_sum, elapsed);
            }
        }

        if (items_read > NUM_ITEMS - tail) {
            tail_sum += item;
        }
        sum += item;

        pthread_cond_signal(&x);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 8) {
        fprintf(stderr, "Usage: %s <w> <r> <seed> <range> <NUM_ITEMS> <head> <tail>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    NUM_WRITERS = atoi(argv[1]);
    NUM_READERS = atoi(argv[2]);
    seed = atoi(argv[3]);
    range = atoi(argv[4]);
    NUM_ITEMS = atoi(argv[5]);
    head = atoi(argv[6]);
    tail = atoi(argv[7]);

    if (NUM_WRITERS <= 0 || NUM_READERS <= 0 || range <= 0 || NUM_ITEMS <= 0 ||
        head < 0 || head > NUM_ITEMS || tail < 0 || tail > NUM_ITEMS) {
        fprintf(stderr, "Invalid input arguments\n");
        return EXIT_FAILURE;
    }

    srand((unsigned int)seed);

    writeptr = fopen("abc.txt", "w");
    if (!writeptr) {
        perror("fopen for writing");
        return EXIT_FAILURE;
    }

    readptr = fopen("abc.txt", "r");
    if (!readptr) {
        perror("fopen for reading");
        fclose(writeptr);
        return EXIT_FAILURE;
    }

    pthread_t *writers = malloc((size_t)NUM_WRITERS * sizeof(pthread_t));
    pthread_t *readers = malloc((size_t)NUM_READERS * sizeof(pthread_t));
    if (!writers || !readers) {
        perror("malloc");
        free(writers);
        free(readers);
        fclose(readptr);
        fclose(writeptr);
        return EXIT_FAILURE;
    }

    gettimeofday(&start, NULL);

    for (int i = 0; i < NUM_WRITERS; i++) {
        pthread_create(&writers[i], NULL, writes, NULL);
    }
    for (int i = 0; i < NUM_READERS; i++) {
        pthread_create(&readers[i], NULL, reads, NULL);
    }

    for (int i = 0; i < NUM_WRITERS; i++) {
        pthread_join(writers[i], NULL);
    }
    for (int i = 0; i < NUM_READERS; i++) {
        pthread_join(readers[i], NULL);
    }

    printf("%lld\n", tail_sum);
    printf("%lld\n", sum);

    free(writers);
    free(readers);
    fclose(readptr);
    fclose(writeptr);
    pthread_cond_destroy(&x);
    pthread_mutex_destroy(&lock);
    return 0;
}
