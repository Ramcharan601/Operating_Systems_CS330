#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

int n;
int *arr;

double mean;
int max;
int min;

/* Read integers from the file using getline() and strtok() */
int readfile(const char *path) {
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    char *line = NULL;
    size_t size = 0;
    ssize_t nread;

    int capacity = 16;
    int count = 0;
    arr = malloc((size_t)capacity * sizeof(int));
    if (arr == NULL) {
        perror("malloc");
        fclose(f);
        exit(EXIT_FAILURE);
    }

    while ((nread = getline(&line, &size, f)) != -1) {
        char *token = strtok(line, " \t\n\r");
        while (token != NULL) {
            char *endptr;
            long value = strtol(token, &endptr, 10);
            if (*token == '\0' || *endptr != '\0' ||
                value < -2147483648L || value > 2147483647L) {
                fprintf(stderr, "Invalid integer: %s\n", token);
                free(line);
                free(arr);
                fclose(f);
                exit(EXIT_FAILURE);
            }

            if (count == capacity) {
                capacity *= 2;
                int *temp = realloc(arr, (size_t)capacity * sizeof(int));
                if (temp == NULL) {
                    perror("realloc");
                    free(line);
                    free(arr);
                    fclose(f);
                    exit(EXIT_FAILURE);
                }
                arr = temp;
            }

            arr[count++] = (int)value;
            token = strtok(NULL, " \t\n\r");
        }
    }

    free(line);
    fclose(f);
    return count;
}

void *reader_avg(void *arg) {
    (void)arg;
    long long total = 0;
    for (int i = 0; i < n; i++) {
        total += arr[i];
    }
    mean = (double)total / n;
    return NULL;
}

void *reader_max(void *arg) {
    (void)arg;
    max = arr[0];
    for (int i = 1; i < n; i++) {
        if (arr[i] > max) {
            max = arr[i];
        }
    }
    return NULL;
}

void *reader_min(void *arg) {
    (void)arg;
    min = arr[0];
    for (int i = 1; i < n; i++) {
        if (arr[i] < min) {
            min = arr[i];
        }
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    n = readfile(argv[1]);
    if (n == 0) {
        fprintf(stderr, "Error: input file contains no integers\n");
        free(arr);
        return 1;
    }

    pthread_t a, b, c;
    pthread_create(&a, NULL, reader_avg, NULL);
    pthread_create(&b, NULL, reader_max, NULL);
    pthread_create(&c, NULL, reader_min, NULL);

    pthread_join(a, NULL);
    pthread_join(b, NULL);
    pthread_join(c, NULL);

    printf("The average value is %.2f\n", mean);
    printf("The minimum value is %d\n", min);
    printf("The maximum value is %d\n", max);

    free(arr);
    return 0;
}
