
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/types.h>

int n;
int *arr;

double mean;
int max;
int min;

// Read integers from the file using getline() and strtok().
int readfile(const char *path)
{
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

    arr = malloc(capacity * sizeof(int));

    if (arr == NULL) {
        perror("malloc");
        fclose(f);
        exit(EXIT_FAILURE);
    }

    // Read the file one line at a time.
    while ((nread = getline(&line, &size, f)) != -1) {
        char *token = strtok(line, " \t\n\r");

        // Extract every integer from the current line.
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

            // Increase capacity if the array is full.
            if (count == capacity) {
                capacity *= 2;

                int *temp = realloc(
                    arr, capacity * sizeof(int)
                );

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

    if (ferror(f)) {
        perror("getline");
        free(line);
        free(arr);
        fclose(f);
        exit(EXIT_FAILURE);
    }

    free(line);
    fclose(f);

    return count;
}

// Thread 1: Calculate the average.
void *reader1(void *arg)
{
    long long total = 0;

    for (int i = 0; i < n; i++) {
        total += arr[i];
    }

    mean = (double)total / n;

    return NULL;
}

// Thread 2: Calculate the maximum.
void *reader2(void *arg)
{
    max = arr[0];

    for (int i = 1; i < n; i++) {
        if (arr[i] > max) {
            max = arr[i];
        }
    }

    return NULL;
}

// Thread 3: Calculate the minimum.
void *reader3(void *arg)
{
    min = arr[0];

    for (int i = 1; i < n; i++) {
        if (arr[i] < min) {
            min = arr[i];
        }
    }

    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    // Read all numbers into the array.
    n = readfile(argv[1]);

    if (n == 0) {
        fprintf(stderr, "Error: input file contains no integers\n");
        free(arr);
        return 1;
    }

    pthread_t a, b, c;
    int rc;

    // Create all three worker threads.
    rc = pthread_create(&a, NULL, reader1, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_create failed: %d\n", rc);
        free(arr);
        return 1;
    }

    rc = pthread_create(&b, NULL, reader2, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_create failed: %d\n", rc);
        pthread_join(a, NULL);
        free(arr);
        return 1;
    }

    rc = pthread_create(&c, NULL, reader3, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_create failed: %d\n", rc);
        pthread_join(a, NULL);
        pthread_join(b, NULL);
        free(arr);
        return 1;
    }

    // Wait for all three threads to complete.
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    pthread_join(c, NULL);

    printf("The average value is %.2f\n", mean);
    printf("The minimum value is %d\n", min);
    printf("The maximum value is %d\n", max);

    free(arr);

    return 0;
}
