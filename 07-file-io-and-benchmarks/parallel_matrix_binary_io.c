#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int id;
    long long start_row;
    long long num_rows;
} tharg;

long long M, N, P, seed1, seed2, range1, range2, T;
long long **a, **b, **bread;

void *multiply_rows(void *arg) {
    tharg x = *(tharg *)arg;
    if (x.num_rows <= 0) {
        return NULL;
    }

    FILE *f = fopen("A.mat", "rb");
    FILE *w = fopen("C.mat", "r+b");
    if (!f || !w) {
        perror("fopen in worker thread");
        if (f) fclose(f);
        if (w) fclose(w);
        exit(EXIT_FAILURE);
    }

    if (fseek(f, (long)(x.start_row * N * (long long)sizeof(long long)), SEEK_SET) != 0 ||
        fseek(w, (long)(x.start_row * P * (long long)sizeof(long long)), SEEK_SET) != 0) {
        perror("fseek in worker thread");
        fclose(f);
        fclose(w);
        exit(EXIT_FAILURE);
    }

    long long *row_a = malloc((size_t)N * sizeof(long long));
    long long *row_c = malloc((size_t)P * sizeof(long long));
    if (!row_a || !row_c) {
        perror("malloc in worker thread");
        free(row_a);
        free(row_c);
        fclose(f);
        fclose(w);
        exit(EXIT_FAILURE);
    }

    for (long long i = 0; i < x.num_rows; i++) {
        if (fread(row_a, sizeof(long long), (size_t)N, f) != (size_t)N) {
            fprintf(stderr, "Error reading A.mat in thread %d\n", x.id);
            exit(EXIT_FAILURE);
        }
        for (long long j = 0; j < P; j++) {
            long long acc = 0;
            for (long long k = 0; k < N; k++) {
                acc += row_a[k] * bread[k][j];
            }
            row_c[j] = acc;
        }
        if (fwrite(row_c, sizeof(long long), (size_t)P, w) != (size_t)P) {
            fprintf(stderr, "Error writing C.mat in thread %d\n", x.id);
            exit(EXIT_FAILURE);
        }
    }

    free(row_a);
    free(row_c);
    fclose(f);
    fclose(w);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 9) {
        fprintf(stderr,
                "Usage: %s <M> <N> <P> <seed1> <seed2> <range1> <range2> <T>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    M = atoll(argv[1]);
    N = atoll(argv[2]);
    P = atoll(argv[3]);
    seed1 = atoll(argv[4]);
    seed2 = atoll(argv[5]);
    range1 = atoll(argv[6]);
    range2 = atoll(argv[7]);
    T = atoll(argv[8]);

    if (M <= 0 || N <= 0 || P <= 0 || T <= 0 || range1 > range2) {
        fprintf(stderr, "Invalid matrix dimensions, thread count, or range\n");
        return EXIT_FAILURE;
    }
    if (T > M) {
        T = M;
    }

    long long span = range2 - range1 + 1;

    a = malloc((size_t)M * sizeof(long long *));
    b = malloc((size_t)N * sizeof(long long *));
    bread = malloc((size_t)N * sizeof(long long *));
    if (!a || !b || !bread) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    for (long long i = 0; i < M; i++) {
        a[i] = malloc((size_t)N * sizeof(long long));
    }
    for (long long i = 0; i < N; i++) {
        b[i] = malloc((size_t)P * sizeof(long long));
        bread[i] = malloc((size_t)P * sizeof(long long));
    }

    srand((unsigned int)seed1);
    for (long long i = 0; i < M; i++) {
        for (long long j = 0; j < N; j++) {
            a[i][j] = (rand() % span) + range1;
        }
    }

    srand((unsigned int)seed2);
    for (long long i = 0; i < N; i++) {
        for (long long j = 0; j < P; j++) {
            b[i][j] = (rand() % span) + range1;
        }
    }

    FILE *fp = fopen("A.mat", "wb");
    FILE *gp = fopen("B.mat", "wb");
    if (!fp || !gp) {
        perror("fopen A.mat / B.mat");
        return EXIT_FAILURE;
    }
    for (long long i = 0; i < M; i++) {
        fwrite(a[i], sizeof(long long), (size_t)N, fp);
    }
    for (long long i = 0; i < N; i++) {
        fwrite(b[i], sizeof(long long), (size_t)P, gp);
    }
    fclose(fp);
    fclose(gp);

    FILE *bptr = fopen("B.mat", "rb");
    if (!bptr) {
        perror("fopen B.mat");
        return EXIT_FAILURE;
    }
    for (long long i = 0; i < N; i++) {
        if (fread(bread[i], sizeof(long long), (size_t)P, bptr) != (size_t)P) {
            fprintf(stderr, "Error reading B.mat\n");
            fclose(bptr);
            return EXIT_FAILURE;
        }
    }
    fclose(bptr);

    /* Pre-create C.mat once so worker threads can open with r+b without truncating */
    FILE *c_init = fopen("C.mat", "wb");
    if (!c_init) {
        perror("fopen C.mat");
        return EXIT_FAILURE;
    }
    fclose(c_init);

    pthread_t *th = malloc((size_t)T * sizeof(pthread_t));
    tharg *tid = malloc((size_t)T * sizeof(tharg));
    if (!th || !tid) {
        perror("malloc threads");
        return EXIT_FAILURE;
    }

    long long base_rows = M / T;
    long long rem_rows = M % T;
    long long cur_row = 0;
    for (long long i = 0; i < T; i++) {
        tid[i].id = (int)i;
        tid[i].start_row = cur_row;
        tid[i].num_rows = base_rows + (i < rem_rows ? 1 : 0);
        cur_row += tid[i].num_rows;
        pthread_create(&th[i], NULL, multiply_rows, &tid[i]);
    }
    for (long long i = 0; i < T; i++) {
        pthread_join(th[i], NULL);
    }

    FILE *sptr = fopen("C.mat", "rb");
    if (!sptr) {
        perror("fopen C.mat for sum");
        return EXIT_FAILURE;
    }
    long long sum = 0;
    for (long long i = 0; i < M; i++) {
        for (long long j = 0; j < P; j++) {
            long long item = 0;
            if (fread(&item, sizeof(long long), 1, sptr) != 1) {
                fprintf(stderr, "Error reading C.mat\n");
                fclose(sptr);
                return EXIT_FAILURE;
            }
            sum += item;
        }
    }
    fclose(sptr);

    printf("Product matrix C (%lld x %lld) sum = %lld\n", M, P, sum);

    for (long long i = 0; i < M; i++) free(a[i]);
    for (long long i = 0; i < N; i++) {
        free(b[i]);
        free(bread[i]);
    }
    free(a);
    free(b);
    free(bread);
    free(th);
    free(tid);
    return 0;
}
