#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

void *PrintHello(void *threadid) {
    long taskid = *(long *)threadid;
    printf("Hello from thread %ld\n", taskid);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <NUM_THREADS>\n", argv[0]);
        return 1;
    }

    int num_threads = atoi(argv[1]);
    if (num_threads <= 0) {
        fprintf(stderr, "Number of threads must be positive\n");
        return 1;
    }

    pthread_t *threads = malloc((size_t)num_threads * sizeof(pthread_t));
    long *ids = malloc((size_t)num_threads * sizeof(long));
    if (!threads || !ids) {
        perror("malloc");
        free(threads);
        free(ids);
        return 1;
    }

    for (long t = 0; t < num_threads; t++) {
        ids[t] = t;
        printf("Creating thread %ld\n", t);
        int rc = pthread_create(&threads[t], NULL, PrintHello, &ids[t]);
        if (rc) {
            fprintf(stderr, "ERROR; pthread_create() returned %d\n", rc);
            free(threads);
            free(ids);
            return 1;
        }
    }

    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    free(threads);
    free(ids);
    return 0;
}
