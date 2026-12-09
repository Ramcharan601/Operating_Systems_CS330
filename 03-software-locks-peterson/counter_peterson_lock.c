#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

int *p;
int n;

/* Volatile prevents compiler caching across busy-wait loop iterations */
volatile bool flag[2] = {false, false};
volatile int turn = 0;

void *work(void *arg) {
    int id = *(int *)arg;
    int other = 1 - id;

    for (int i = 0; i < n; i++) {
        /* Peterson's Algorithm: Entry Section */
        flag[id] = true;
        turn = other;
        __sync_synchronize(); /* Full memory barrier against CPU/compiler reordering */

        while (turn == other && flag[other]) {
        }

        /* Critical Section */
        *p = *p + 1;

        /* Peterson's Algorithm: Exit Section */
        flag[id] = false;
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <increments_per_thread>\n", argv[0]);
        return EXIT_FAILURE;
    }

    n = atoi(argv[1]);
    if (n <= 0) {
        fprintf(stderr, "Error: argument must be a positive integer.\n");
        return EXIT_FAILURE;
    }

    p = malloc(sizeof(int));
    if (p == NULL) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    printf("(%d) address pointed to by p: %p\n", (int)getpid(), (void *)p);
    *p = 0;

    pthread_t p1, p2;
    int id0 = 0;
    int id1 = 1;

    struct timeval tp_start, tp_end;
    gettimeofday(&tp_start, NULL);

    if (pthread_create(&p1, NULL, work, &id0) != 0 ||
        pthread_create(&p2, NULL, work, &id1) != 0) {
        perror("pthread_create");
        free(p);
        return EXIT_FAILURE;
    }

    pthread_join(p1, NULL);
    pthread_join(p2, NULL);

    gettimeofday(&tp_end, NULL);
    long elapsed = (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
                   (tp_end.tv_usec - tp_start.tv_usec);

    printf("Expected: %d, Final value: %d, Time: %ld microseconds\n",
           2 * n, *p, elapsed);

    free(p);
    return 0;
}
