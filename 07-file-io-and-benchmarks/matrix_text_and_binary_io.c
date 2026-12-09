#include <stdio.h>
#include <stdlib.h>

static void write_matrices(long long r, long long c, long long d,
                           unsigned int seed1, unsigned int seed2,
                           long long range1, long long range2) {
    FILE *fp = fopen("mat1", "w");
    FILE *gp = fopen("mat2", "w");
    if (!fp || !gp) {
        perror("fopen for writing");
        if (fp) fclose(fp);
        if (gp) fclose(gp);
        exit(EXIT_FAILURE);
    }

    long long span = range2 - range1 + 1;

    srand(seed1);
    for (long long i = 0; i < r; i++) {
        for (long long j = 0; j < c; j++) {
            long long item = (rand() % span) + range1;
            fprintf(fp, "%lld%s", item, (j + 1 < c) ? " " : "");
        }
        fprintf(fp, "\n");
    }

    srand(seed2);
    for (long long i = 0; i < c; i++) {
        for (long long j = 0; j < d; j++) {
            long long item = (rand() % span) + range1;
            fprintf(gp, "%lld%s", item, (j + 1 < d) ? " " : "");
        }
        fprintf(gp, "\n");
    }

    fclose(fp);
    fclose(gp);
}

static void read_and_multiply(long long r, long long c, long long d) {
    FILE *f = fopen("mat1", "r");
    FILE *g = fopen("mat2", "r");
    FILE *h = fopen("matmul", "w");
    FILE *f1 = fopen("matmulb", "wb");
    if (!f || !g || !h || !f1) {
        perror("fopen for read/multiply");
        exit(EXIT_FAILURE);
    }

    long long **mat1 = malloc((size_t)r * sizeof(long long *));
    long long **mat2 = malloc((size_t)c * sizeof(long long *));
    long long **prod = malloc((size_t)r * sizeof(long long *));
    if (!mat1 || !mat2 || !prod) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    for (long long i = 0; i < r; i++) {
        mat1[i] = malloc((size_t)c * sizeof(long long));
        prod[i] = malloc((size_t)d * sizeof(long long));
    }
    for (long long i = 0; i < c; i++) {
        mat2[i] = malloc((size_t)d * sizeof(long long));
    }

    long long sum1 = 0, sum2 = 0, sum3 = 0;

    for (long long i = 0; i < r; i++) {
        for (long long j = 0; j < c; j++) {
            if (fscanf(f, "%lld", &mat1[i][j]) != 1) {
                fprintf(stderr, "Error reading mat1\n");
                exit(EXIT_FAILURE);
            }
            sum1 += mat1[i][j];
        }
    }

    for (long long i = 0; i < c; i++) {
        for (long long j = 0; j < d; j++) {
            if (fscanf(g, "%lld", &mat2[i][j]) != 1) {
                fprintf(stderr, "Error reading mat2\n");
                exit(EXIT_FAILURE);
            }
            sum2 += mat2[i][j];
        }
    }

    for (long long i = 0; i < r; i++) {
        for (long long j = 0; j < d; j++) {
            long long acc = 0;
            for (long long k = 0; k < c; k++) {
                acc += mat1[i][k] * mat2[k][j];
            }
            prod[i][j] = acc;
            sum3 += acc;
            fprintf(h, "%lld%s", acc, (j + 1 < d) ? " " : "");
        }
        fprintf(h, "\n");
        fwrite(prod[i], sizeof(long long), (size_t)d, f1);
    }

    printf("sum1=%lld\n", sum1);
    printf("sum2=%lld\n", sum2);
    printf("sum3=%lld\n", sum3);

    for (long long i = 0; i < r; i++) {
        free(mat1[i]);
        free(prod[i]);
    }
    for (long long i = 0; i < c; i++) {
        free(mat2[i]);
    }
    free(mat1);
    free(mat2);
    free(prod);

    fclose(f);
    fclose(g);
    fclose(h);
    fclose(f1);
}

int main(int argc, char *argv[]) {
    if (argc != 8) {
        fprintf(stderr,
                "Usage: %s <ROWS> <COLS> <COLS2> <seed1> <seed2> <range1> <range2>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    long long r = atoll(argv[1]);
    long long c = atoll(argv[2]);
    long long d = atoll(argv[3]);
    unsigned int seed1 = (unsigned int)atoi(argv[4]);
    unsigned int seed2 = (unsigned int)atoi(argv[5]);
    long long range1 = atoll(argv[6]);
    long long range2 = atoll(argv[7]);

    if (r <= 0 || c <= 0 || d <= 0 || range1 > range2) {
        fprintf(stderr, "Invalid dimensions or range\n");
        return EXIT_FAILURE;
    }

    write_matrices(r, c, d, seed1, seed2, range1, range2);
    read_and_multiply(r, c, d);
    return 0;
}
