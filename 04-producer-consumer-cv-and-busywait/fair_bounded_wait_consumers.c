#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

int *a;
int N;
int NUM_ITEMS;
int t;
atomic_int count = 0;
FILE *fp;
int over = 0;

/* Mutex protecting buffer/count between producer and whichever consumer holds cs_lock */
pthread_mutex_t buf_lock = PTHREAD_MUTEX_INITIALIZER;
int head = 0, tail = 0;

/* Bounded-wait spinlock state (Silberschatz et al. compare-and-swap algorithm) */
atomic_bool *waiting;
atomic_int cs_lock = 0;

void *prod(void *arg) {
    (void)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        while (atomic_load(&count) == N) {
        }
        pthread_mutex_lock(&buf_lock);
        a[head] = i;
        head = (head + 1) % N;
        atomic_fetch_add(&count, 1);
        pthread_mutex_unlock(&buf_lock);
    }
    return NULL;
}

void *cons(void *arg) {
    int id = *(int *)arg;

    while (1) {
        /* Bounded-wait entry section using atomic compare-and-swap */
        atomic_store(&waiting[id], true);
        int key = 1;
        while (atomic_load(&waiting[id]) && key == 1) {
            int expected = 0;
            if (atomic_compare_exchange_strong(&cs_lock, &expected, 1)) {
                key = 0;
            }
        }
        atomic_store(&waiting[id], false);

        /* Consumer critical section */
        pthread_mutex_lock(&buf_lock);
        if (over >= NUM_ITEMS) {
            pthread_mutex_unlock(&buf_lock);

            int j = (id + 1) % t;
            while (j != id && !atomic_load(&waiting[j])) {
                j = (j + 1) % t;
            }
            if (j == id) {
                atomic_store(&cs_lock, 0);
            } else {
                atomic_store(&waiting[j], false);
            }
            break;
        } else if (atomic_load(&count) > 0) {
            int val = a[tail];
            tail = (tail + 1) % N;
            atomic_fetch_sub(&count, 1);
            over++;
            fprintf(fp, "Thread ID %d : %d\n", id, val);
            pthread_mutex_unlock(&buf_lock);

            /* Bounded-wait exit section: pass turn fairly to next waiting thread */
            int j = (id + 1) % t;
            while (j != id && !atomic_load(&waiting[j])) {
                j = (j + 1) % t;
            }
            if (j == id) {
                atomic_store(&cs_lock, 0);
            } else {
                atomic_store(&waiting[j], false);
            }
        } else {
            /* Buffer empty: release lock so another consumer / producer can proceed */
            pthread_mutex_unlock(&buf_lock);
            atomic_store(&cs_lock, 0);
        }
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
    t = atoi(argv[3]);
    if (N <= 0 || NUM_ITEMS < 0 || t <= 0) {
        fprintf(stderr, "Invalid input values\n");
        return 1;
    }

    char out_file[64];
    snprintf(out_file, sizeof(out_file), "output_%d", t);
    fp = fopen(out_file, "w");
    if (!fp) {
        perror("fopen");
        return 1;
    }

    a = malloc((size_t)N * sizeof(int));
    waiting = calloc((size_t)t, sizeof(atomic_bool));
    int *thread_ids = malloc((size_t)t * sizeof(int));
    pthread_t *c = malloc((size_t)t * sizeof(pthread_t));
    if (!a || !waiting || !thread_ids || !c) {
        perror("malloc");
        free(a);
        free(waiting);
        free(thread_ids);
        free(c);
        fclose(fp);
        return 1;
    }

    struct timeval tp_start, tp_end;
    gettimeofday(&tp_start, NULL);

    pthread_t p;
    pthread_create(&p, NULL, prod, NULL);
    for (int i = 0; i < t; i++) {
        thread_ids[i] = i;
        pthread_create(&c[i], NULL, cons, &thread_ids[i]);
    }

    pthread_join(p, NULL);
    for (int i = 0; i < t; i++) {
        pthread_join(c[i], NULL);
    }

    gettimeofday(&tp_end, NULL);
    long time_diff = (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
                     (tp_end.tv_usec - tp_start.tv_usec);
    printf("%d %ld\n", over, time_diff);

    fclose(fp);
    free(a);
    free(waiting);
    free(thread_ids);
    free(c);
    pthread_mutex_destroy(&buf_lock);
    return 0;
}
