#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

int *p;
int n;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void *work(void *arg) {
    (void)arg;
    printf("address pointed to by p: %p\n", (void *)p);
    for (int i = 0; i < n; i++) {
        pthread_mutex_lock(&lock);
        *p = *p + 1;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    struct timeval tp_start, tp_end;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <increments_per_thread>\n", argv[0]);
        return 1;
    }

    n = atoi(argv[1]);
    if (n <= 0) {
        fprintf(stderr, "Error: increments must be positive\n");
        return 1;
    }

    p = malloc(sizeof(int));
    assert(p != NULL);
    printf("(%d) address pointed to by p: %p\n", (int)getpid(), (void *)p);
    *p = 0;

    pthread_t p1, p2;
    gettimeofday(&tp_start, NULL);
    pthread_create(&p1, NULL, work, NULL);
    pthread_create(&p2, NULL, work, NULL);
    pthread_join(p1, NULL);
    pthread_join(p2, NULL);
    gettimeofday(&tp_end, NULL);

    long elapsed = (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
                   (tp_end.tv_usec - tp_start.tv_usec);
    printf("Final value : %d, Time: %ld microseconds\n", *p, elapsed);

    free(p);
    pthread_mutex_destroy(&lock);
    return 0;
}
