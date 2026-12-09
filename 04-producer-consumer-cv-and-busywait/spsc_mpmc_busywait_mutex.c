#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

int N;
int NUM_ITEMS;
int NUM_THREADS;

int head = 0;
int tail = 0;
int count = 0;

int *buffer;
int items_read = 0;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
FILE *fp;

void *producer(void *arg) {
    (void)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        while (1) {
            pthread_mutex_lock(&lock);
            if (count < N) {
                buffer[head] = i;
                head = (head + 1) % N;
                count++;
                pthread_mutex_unlock(&lock);
                break;
            }
            pthread_mutex_unlock(&lock);
        }
    }
    return NULL;
}

void *consumer(void *arg) {
    (void)arg;
    while (1) {
        pthread_mutex_lock(&lock);
        if (items_read >= NUM_ITEMS) {
            pthread_mutex_unlock(&lock);
            break;
        }
        if (count > 0) {
            int item = buffer[tail];
            tail = (tail + 1) % N;
            count--;
            items_read++;
            fprintf(fp, "%d\n", item);
        }
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <N> <NUM_ITEMS> <NUM_CONSUMERS>\n", argv[0]);
        return 1;
    }

    N = atoi(argv[1]);
    NUM_ITEMS = atoi(argv[2]);
    NUM_THREADS = atoi(argv[3]);

    if (N <= 0 || NUM_ITEMS < 0 || NUM_THREADS <= 0) {
        fprintf(stderr, "Invalid input values\n");
        return 1;
    }

    buffer = calloc((size_t)N, sizeof(int));
    if (!buffer) {
        perror("calloc");
        return 1;
    }

    char filename[64];
    snprintf(filename, sizeof(filename), "output_%d", NUM_THREADS);
    fp = fopen(filename, "w");
    if (!fp) {
        perror("fopen");
        free(buffer);
        return 1;
    }

    pthread_t p;
    pthread_t *cons = malloc((size_t)NUM_THREADS * sizeof(pthread_t));
    if (!cons) {
        perror("malloc");
        fclose(fp);
        free(buffer);
        return 1;
    }

    struct timeval tp_start, tp_end;
    gettimeofday(&tp_start, NULL);

    pthread_create(&p, NULL, producer, NULL);
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&cons[i], NULL, consumer, NULL);
    }

    pthread_join(p, NULL);
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(cons[i], NULL);
    }

    gettimeofday(&tp_end, NULL);
    long elapsed = (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
                   (tp_end.tv_usec - tp_start.tv_usec);

    printf("%d %ld\n", items_read, elapsed);

    fclose(fp);
    free(cons);
    free(buffer);
    pthread_mutex_destroy(&lock);
    return 0;
}
