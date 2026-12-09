#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

static int cmp(const void *p1, const void *p2) {
    int a = *(const int *)p1;
    int b = *(const int *)p2;
    if (a > b) return 1;
    if (a < b) return -1;
    return 0;
}

typedef struct {
    int *array;
    int start;
    int length;
} ThreadArg;

void *sort_thread(void *arg) {
    ThreadArg *t = (ThreadArg *)arg;
    if (t->length > 0) {
        qsort(t->array + t->start, (size_t)t->length, sizeof(int), cmp);
    }
    return NULL;
}

int *merge(const int *a, int n, const int *b, int m) {
    int *ans = malloc((size_t)(m + n) * sizeof(int));
    if (!ans) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    int i = 0, j = 0, t = 0;
    while (i < n && j < m) {
        if (a[i] < b[j]) {
            ans[t++] = a[i++];
        } else {
            ans[t++] = b[j++];
        }
    }
    while (i < n) ans[t++] = a[i++];
    while (j < m) ans[t++] = b[j++];
    return ans;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <file> <num_threads>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *stream = fopen(argv[1], "r");
    if (stream == NULL) {
        perror("fopen");
        return EXIT_FAILURE;
    }

    int capacity = 1024;
    int *arr = malloc((size_t)capacity * sizeof(int));
    if (!arr) {
        perror("malloc");
        fclose(stream);
        return EXIT_FAILURE;
    }

    int cnt = 0;
    char *line = NULL;
    size_t size = 0;
    while (getline(&line, &size, stream) != -1) {
        char *saveptr = NULL;
        char *token = strtok_r(line, " \t\r\n", &saveptr);
        while (token != NULL) {
            if (cnt >= capacity) {
                capacity *= 2;
                int *tmp = realloc(arr, (size_t)capacity * sizeof(int));
                if (!tmp) {
                    perror("realloc");
                    free(line);
                    free(arr);
                    fclose(stream);
                    return EXIT_FAILURE;
                }
                arr = tmp;
            }
            arr[cnt++] = atoi(token);
            token = strtok_r(NULL, " \t\r\n", &saveptr);
        }
    }
    free(line);
    fclose(stream);

    int T = atoi(argv[2]);
    if (T <= 0) T = 1;
    if (cnt == 0) {
        FILE *f = fopen("sorted.txt", "w");
        if (f) fclose(f);
        free(arr);
        printf("Time: 0 microseconds (empty input)\n");
        return 0;
    }
    if (T > cnt) T = cnt;

    pthread_t *p = malloc((size_t)T * sizeof(pthread_t));
    ThreadArg *args = malloc((size_t)T * sizeof(ThreadArg));
    if (!p || !args) {
        perror("malloc");
        free(p);
        free(args);
        free(arr);
        return EXIT_FAILURE;
    }

    int base_size = cnt / T;
    int remainder = cnt % T;
    int current_start = 0;

    struct timeval tp_start, tp_end;
    gettimeofday(&tp_start, NULL);

    for (int i = 0; i < T; i++) {
        args[i].array = arr;
        args[i].start = current_start;
        args[i].length = base_size + ((i < remainder) ? 1 : 0);
        current_start += args[i].length;
        int rc = pthread_create(&p[i], NULL, sort_thread, &args[i]);
        if (rc != 0) {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < T; i++) {
        pthread_join(p[i], NULL);
    }

    int *curr_merged = malloc((size_t)args[0].length * sizeof(int));
    if (!curr_merged) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    memcpy(curr_merged, arr, (size_t)args[0].length * sizeof(int));
    int curr_length = args[0].length;

    for (int i = 1; i < T; i++) {
        int *next_merged = merge(curr_merged, curr_length,
                                 arr + args[i].start, args[i].length);
        free(curr_merged);
        curr_merged = next_merged;
        curr_length += args[i].length;
    }

    gettimeofday(&tp_end, NULL);

    FILE *f = fopen("sorted.txt", "w");
    if (f == NULL) {
        perror("fopen output");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < curr_length; i++) {
        fprintf(f, "%d%s", curr_merged[i], (i + 1 < curr_length) ? " " : "");
    }
    fprintf(f, "\n");
    fclose(f);

    long time_taken = (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
                      (tp_end.tv_usec - tp_start.tv_usec);
    printf("Sorted %d integers with %d threads in %ld microseconds -> sorted.txt\n",
           curr_length, T, time_taken);

    free(p);
    free(args);
    free(arr);
    free(curr_merged);
    return 0;
}
