#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

static long elapsed_us(struct timeval s, struct timeval e) {
    return (e.tv_sec - s.tv_sec) * 1000000L + (e.tv_usec - s.tv_usec);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <seed> <num_reads>\n", argv[0]);
        return EXIT_FAILURE;
    }

    unsigned int seed = (unsigned int)atoi(argv[1]);
    long long number = atoll(argv[2]);
    if (number <= 0) {
        fprintf(stderr, "Error: num_reads must be positive\n");
        return EXIT_FAILURE;
    }

    FILE *h = fopen("matmulb", "rb");
    if (!h) {
        perror("fopen matmulb");
        return EXIT_FAILURE;
    }

    if (fseek(h, 0, SEEK_END) != 0) {
        perror("fseek");
        fclose(h);
        return EXIT_FAILURE;
    }

    long file_bytes = ftell(h);
    if (file_bytes <= 0 || file_bytes % (long)sizeof(long long) != 0) {
        fprintf(stderr, "Error: invalid or empty matmulb file\n");
        fclose(h);
        return EXIT_FAILURE;
    }

    long long total_elements = file_bytes / (long long)sizeof(long long);

    /* Benchmark 1: Random reads using fseek + fread */
    srand(seed);
    volatile long long checksum_rand = 0;
    struct timeval start, end;

    gettimeofday(&start, NULL);
    for (long long i = 0; i < number; i++) {
        long long idx = rand() % total_elements;
        long long val = 0;
        if (fseek(h, (long)(idx * (long long)sizeof(long long)), SEEK_SET) != 0 ||
            fread(&val, sizeof(long long), 1, h) != 1) {
            perror("random read");
            fclose(h);
            return EXIT_FAILURE;
        }
        checksum_rand += val;
    }
    gettimeofday(&end, NULL);
    long rand_us = elapsed_us(start, end);

    /* Benchmark 2: Sequential reads from start of file */
    rewind(h);
    volatile long long checksum_seq = 0;

    gettimeofday(&start, NULL);
    for (long long i = 0; i < number; i++) {
        long long val = 0;
        if (fread(&val, sizeof(long long), 1, h) != 1) {
            if (feof(h)) {
                rewind(h);
                if (fread(&val, sizeof(long long), 1, h) != 1) {
                    perror("sequential read after rewind");
                    fclose(h);
                    return EXIT_FAILURE;
                }
            } else {
                perror("sequential read");
                fclose(h);
                return EXIT_FAILURE;
            }
        }
        checksum_seq += val;
    }
    gettimeofday(&end, NULL);
    long seq_us = elapsed_us(start, end);

    printf("Elements in matmulb: %lld, Reads performed: %lld\n",
           total_elements, number);
    printf("Random read time     : %ld microseconds (checksum=%lld)\n",
           rand_us, checksum_rand);
    printf("Sequential read time : %ld microseconds (checksum=%lld)\n",
           seq_us, checksum_seq);

    fclose(h);
    return 0;
}
