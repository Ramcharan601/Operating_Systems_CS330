#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

int n;
int t;

long long *sum;
long long sum2 = 0;

typedef struct {
    int id;
    pthread_mutex_t *lock;
} my_arg;

/* Method 1: Each thread writes to its own slot in the partial-sum array */
void *runner1(void *arg) {
    int taskid = *(int *)arg;
    int lower = taskid * (n / t);
    int upper = (taskid == t - 1) ? n : lower + (n / t);

    sum[taskid] = 0;
    for (int j = lower + 1; j <= upper; j++) {
        sum[taskid] += j;
    }
    return NULL;
}

/* Method 2: All threads update one shared sum protected by a mutex */
void *runner2(void *arg) {
    my_arg *x = (my_arg *)arg;
    pthread_mutex_t *curr_lock = x->lock;
    int taskid = x->id;

    int lower = taskid * (n / t);
    int upper = (taskid == t - 1) ? n : lower + (n / t);

    for (int j = lower + 1; j <= upper; j++) {
        pthread_mutex_lock(curr_lock);
        sum2 += j;
        pthread_mutex_unlock(curr_lock);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <N> <num_threads>\n", argv[0]);
        return 1;
    }

    n = atoi(argv[1]);
    t = atoi(argv[2]);
    if (n < 0 || t <= 0) {
        fprintf(stderr, "N must be non-negative and num_threads must be positive\n");
        return 1;
    }

    sum = calloc((size_t)t, sizeof(long long));
    if (!sum) {
        perror("calloc");
        return 1;
    }

    struct timeval tp_start, tp_end;

    /* METHOD 1: SUM ARRAY (LOCK-FREE REDUCTION) */
    gettimeofday(&tp_start, NULL);
    int *idx = malloc((size_t)t * sizeof(int));
    pthread_t *workers1 = malloc((size_t)t * sizeof(pthread_t));
    if (!idx || !workers1) {
        perror("malloc");
        free(idx);
        free(workers1);
        free(sum);
        return 1;
    }

    for (int i = 0; i < t; i++) {
        idx[i] = i;
        pthread_create(&workers1[i], NULL, runner1, &idx[i]);
    }
    for (int i = 0; i < t; i++) {
        pthread_join(workers1[i], NULL);
    }

    long long total_sum = 0;
    for (int i = 0; i < t; i++) {
        total_sum += sum[i];
    }
    gettimeofday(&tp_end, NULL);

    printf("Without Lock (Partial Sum Array): %lld\n", total_sum);
    printf("Time: %ld microseconds\n",
           (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
               (tp_end.tv_usec - tp_start.tv_usec));

    free(idx);
    free(workers1);

    /* METHOD 2: SHARED SUM (MUTEX PER ITERATION) */
    sum2 = 0;
    gettimeofday(&tp_start, NULL);

    my_arg *p = malloc((size_t)t * sizeof(my_arg));
    pthread_t *workers2 = malloc((size_t)t * sizeof(pthread_t));
    pthread_mutex_t *lock2 = malloc(sizeof(pthread_mutex_t));
    if (!p || !workers2 || !lock2) {
        perror("malloc");
        free(p);
        free(workers2);
        free(lock2);
        free(sum);
        return 1;
    }

    pthread_mutex_init(lock2, NULL);
    for (int i = 0; i < t; i++) {
        p[i].id = i;
        p[i].lock = lock2;
        pthread_create(&workers2[i], NULL, runner2, &p[i]);
    }
    for (int i = 0; i < t; i++) {
        pthread_join(workers2[i], NULL);
    }
    gettimeofday(&tp_end, NULL);

    printf("With Lock (Shared Variable): %lld\n", sum2);
    printf("Time: %ld microseconds\n",
           (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
               (tp_end.tv_usec - tp_start.tv_usec));

    pthread_mutex_destroy(lock2);
    free(lock2);
    free(p);
    free(workers2);
    free(sum);
    return 0;
}
