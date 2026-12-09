#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

#define MOD 1000000007

typedef struct {
    int id;
    int lower;
    int upper;
} t_index;

long long *arr;

void multiply(long long F[2][2], long long M[2][2]) {
    long long x = (F[0][0] * M[0][0] + F[0][1] * M[1][0]) % MOD;
    long long y = (F[0][0] * M[0][1] + F[0][1] * M[1][1]) % MOD;
    long long z = (F[1][0] * M[0][0] + F[1][1] * M[1][0]) % MOD;
    long long w = (F[1][0] * M[0][1] + F[1][1] * M[1][1]) % MOD;

    F[0][0] = x;
    F[0][1] = y;
    F[1][0] = z;
    F[1][1] = w;
}

void power(long long F[2][2], int n) {
    if (n == 0 || n == 1) return;
    long long M[2][2] = {{1, 1}, {1, 0}};

    power(F, n / 2);
    multiply(F, F);

    if (n % 2 != 0) {
        multiply(F, M);
    }
}

/* Returns the n-th Fibonacci number mod MOD in O(log n) time */
long long get_fib(int n) {
    if (n == 0) return 0;
    if (n == 1) return 1;
    long long F[2][2] = {{1, 1}, {1, 0}};
    power(F, n - 1);
    return F[0][0];
}

void *compute(void *arg) {
    t_index q = *(t_index *)arg;
    int lower = q.lower;
    int upper = q.upper;

    if (lower > upper) return NULL;

    /* Compute starting pair for this chunk in O(log n), then fill linearly */
    arr[lower] = get_fib(lower);
    if (lower + 1 <= upper) {
        arr[lower + 1] = get_fib(lower + 1);
    }
    for (int i = lower + 2; i <= upper; i++) {
        arr[i] = (arr[i - 1] + arr[i - 2]) % MOD;
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <num_fibonacci> <max_threads>\n", argv[0]);
        return 1;
    }

    int total_fib = atoi(argv[1]);
    int max_threads = atoi(argv[2]);
    if (total_fib <= 0 || max_threads <= 0) {
        fprintf(stderr, "Error: both arguments must be positive integers\n");
        return 1;
    }

    arr = malloc((size_t)total_fib * sizeof(long long));
    if (!arr) {
        perror("malloc");
        return 1;
    }

    for (int t = 1; t <= max_threads; t++) {
        t_index *a = malloc((size_t)t * sizeof(t_index));
        pthread_t *threads = malloc((size_t)t * sizeof(pthread_t));
        if (!a || !threads) {
            perror("malloc");
            free(a);
            free(threads);
            free(arr);
            return 1;
        }

        struct timeval start, end;
        gettimeofday(&start, NULL);

        for (int i = 0; i < t; i++) {
            a[i].id = i;
            a[i].lower = i * (total_fib / t);
            a[i].upper = (i == t - 1) ? total_fib - 1 : (i + 1) * (total_fib / t) - 1;
            pthread_create(&threads[i], NULL, compute, &a[i]);
        }

        for (int i = 0; i < t; i++) {
            pthread_join(threads[i], NULL);
        }

        gettimeofday(&end, NULL);
        long elapsed_usec = (end.tv_sec - start.tv_sec) * 1000000L +
                            (end.tv_usec - start.tv_usec);

        for (int i = 0; i < total_fib; i++) {
            printf("%lld ", arr[i]);
        }
        printf("\n");
        printf("Time with %d threads: %ld microseconds\n", t, elapsed_usec);

        free(a);
        free(threads);
    }

    free(arr);
    return 0;
}
