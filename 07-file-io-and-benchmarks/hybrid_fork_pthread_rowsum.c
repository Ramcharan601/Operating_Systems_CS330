#include "portable_sem.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    long long start_row;
    long long start_col;
    long long num_rows;
    long long num_cols;
} tharg;

long long M, N, seed, range1, range2, C, T;
double **mat;
sem_t *row_sems;
double *row_buf;

void *sum_block(void *arg) {
    tharg x = *(tharg *)arg;
    for (long long i = 0; i < x.num_rows; i++) {
        double local_row_sum = 0.0;
        for (long long j = 0; j < x.num_cols; j++) {
            local_row_sum += mat[x.start_row + i][x.start_col + j];
        }
        sem_wait(&row_sems[i]);
        row_buf[i] += local_row_sum;
        sem_post(&row_sems[i]);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 8) {
        fprintf(stderr,
                "Usage: %s <M> <N> <seed> <range1> <range2> <num_procs> <threads_per_proc>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    M = atoll(argv[1]);
    N = atoll(argv[2]);
    seed = atoll(argv[3]);
    range1 = atoll(argv[4]);
    range2 = atoll(argv[5]);
    C = atoll(argv[6]);
    T = atoll(argv[7]);

    if (M <= 0 || N <= 0 || C <= 0 || T <= 0 || range1 > range2) {
        fprintf(stderr, "Invalid matrix dimensions, process/thread counts, or range\n");
        return EXIT_FAILURE;
    }
    if (C > M) C = M;
    if (T > N) T = N;

    mat = malloc((size_t)M * sizeof(double *));
    if (!mat) {
        perror("malloc");
        return EXIT_FAILURE;
    }
    for (long long i = 0; i < M; i++) {
        mat[i] = malloc((size_t)N * sizeof(double));
        if (!mat[i]) {
            perror("malloc");
            return EXIT_FAILURE;
        }
    }

    long long span = range2 - range1 + 1;
    srand((unsigned int)seed);
    for (long long i = 0; i < M; i++) {
        for (long long j = 0; j < N; j++) {
            mat[i][j] = (double)((rand() % span) + range1);
        }
    }

    /* Pre-create binary output file so child processes can open with r+b */
    FILE *init = fopen("rowsums", "wb");
    if (!init) {
        perror("fopen rowsums");
        return EXIT_FAILURE;
    }
    fclose(init);

    long long base_rows = M / C;
    long long rem_rows = M % C;
    long long cur_row = 0;

    for (long long p = 0; p < C; p++) {
        long long proc_rows = base_rows + (p < rem_rows ? 1 : 0);
        long long proc_start_row = cur_row;
        cur_row += proc_rows;

        pid_t rc = fork();
        if (rc < 0) {
            perror("fork");
            exit(EXIT_FAILURE);
        } else if (rc == 0) {
            row_sems = malloc((size_t)proc_rows * sizeof(sem_t));
            row_buf = calloc((size_t)proc_rows, sizeof(double));
            pthread_t *th = malloc((size_t)T * sizeof(pthread_t));
            tharg *tid = malloc((size_t)T * sizeof(tharg));
            if (!row_sems || !row_buf || !th || !tid) {
                perror("malloc in child");
                exit(EXIT_FAILURE);
            }

            for (long long j = 0; j < proc_rows; j++) {
                sem_init(&row_sems[j], 0, 1);
            }

            long long base_cols = N / T;
            long long rem_cols = N % T;
            long long cur_col = 0;
            for (long long j = 0; j < T; j++) {
                tid[j].start_row = proc_start_row;
                tid[j].start_col = cur_col;
                tid[j].num_rows = proc_rows;
                tid[j].num_cols = base_cols + (j < rem_cols ? 1 : 0);
                cur_col += tid[j].num_cols;
                pthread_create(&th[j], NULL, sum_block, &tid[j]);
            }

            for (long long j = 0; j < T; j++) {
                pthread_join(th[j], NULL);
            }

            FILE *f = fopen("rowsums", "r+b");
            if (!f) {
                perror("fopen rowsums in child");
                exit(EXIT_FAILURE);
            }
            if (fseek(f, (long)(proc_start_row * (long long)sizeof(double)), SEEK_SET) != 0 ||
                fwrite(row_buf, sizeof(double), (size_t)proc_rows, f) != (size_t)proc_rows) {
                perror("write rowsums in child");
                fclose(f);
                exit(EXIT_FAILURE);
            }
            fclose(f);

            for (long long j = 0; j < proc_rows; j++) {
                sem_destroy(&row_sems[j]);
            }
            free(row_sems);
            free(row_buf);
            free(th);
            free(tid);
            for (long long i = 0; i < M; i++) free(mat[i]);
            free(mat);
            exit(EXIT_SUCCESS);
        }
    }

    for (long long p = 0; p < C; p++) {
        wait(NULL);
    }

    FILE *sptr = fopen("rowsums", "rb");
    if (!sptr) {
        perror("fopen rowsums for reading");
        return EXIT_FAILURE;
    }

    double total_sum = 0.0;
    for (long long i = 0; i < M; i++) {
        double row_sum = 0.0;
        if (fread(&row_sum, sizeof(double), 1, sptr) != 1) {
            fprintf(stderr, "Error reading rowsums\n");
            fclose(sptr);
            return EXIT_FAILURE;
        }
        total_sum += row_sum;
    }
    fclose(sptr);

    printf("Matrix (%lld x %lld) total sum across %lld procs x %lld threads = %.2f\n",
           M, N, C, T, total_sum);

    for (long long i = 0; i < M; i++) free(mat[i]);
    free(mat);
    return 0;
}
