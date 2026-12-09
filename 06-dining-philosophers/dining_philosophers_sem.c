#define _POSIX_C_SOURCE 200809L
#include "portable_sem.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_PHIL 10
#define MAX_EATS 10

#define THINKING 0
#define HUNGRY 1
#define EATING 2

int N;
int state[MAX_PHIL];
sem_t s[MAX_PHIL];
sem_t lock;

int think_times[MAX_PHIL][MAX_EATS];
int num_eats[MAX_PHIL];

static int left(int i) { return (i + N - 1) % N; }
static int right(int i) { return (i + 1) % N; }

static void think(int i, int t) {
    printf("Philosopher %d is thinking\n", i + 1);
    sleep((unsigned int)t);
}

static void eat(int i) {
    printf("Philosopher %d is eating\n", i + 1);
    sleep(2);
}

static void test(int i) {
    if (state[i] == HUNGRY &&
        state[left(i)] != EATING &&
        state[right(i)] != EATING) {
        state[i] = EATING;
        sem_post(&s[i]);
    }
}

static void get_forks(int i) {
    sem_wait(&lock);
    state[i] = HUNGRY;
    test(i);
    sem_post(&lock);
    sem_wait(&s[i]);
}

static void put_forks(int i) {
    sem_wait(&lock);
    state[i] = THINKING;
    test(left(i));
    test(right(i));
    sem_post(&lock);
}

void *philosopher(void *arg) {
    int i = *(int *)arg;
    for (int k = 0; k < num_eats[i]; k++) {
        think(i, think_times[i][k]);
        get_forks(i);
        eat(i);
        put_forks(i);
    }
    printf("Philosopher %d is done\n", i + 1);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (!fp) {
        perror("fopen");
        return 1;
    }

    char *line = NULL;
    size_t len = 0;

    if (getline(&line, &len, fp) != -1) {
        N = atoi(line);
    }
    if (N < 2 || N > MAX_PHIL) {
        fprintf(stderr, "Error: number of philosophers must be between 2 and %d\n", MAX_PHIL);
        free(line);
        fclose(fp);
        return 1;
    }

    for (int i = 0; i < N; i++) {
        num_eats[i] = 0;
        if (getline(&line, &len, fp) != -1) {
            char *saveptr = NULL;
            char *token = strtok_r(line, " \t\r\n", &saveptr);
            while (token != NULL && num_eats[i] < MAX_EATS) {
                think_times[i][num_eats[i]++] = atoi(token);
                token = strtok_r(NULL, " \t\r\n", &saveptr);
            }
        }
    }
    fclose(fp);
    free(line);

    sem_init(&lock, 0, 1);
    for (int i = 0; i < N; i++) {
        sem_init(&s[i], 0, 0);
        state[i] = THINKING;
    }

    pthread_t threads[MAX_PHIL];
    int ids[MAX_PHIL];
    for (int i = 0; i < N; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, philosopher, &ids[i]);
    }
    for (int i = 0; i < N; i++) {
        pthread_join(threads[i], NULL);
    }

    sem_destroy(&lock);
    for (int i = 0; i < N; i++) {
        sem_destroy(&s[i]);
    }
    return 0;
}
