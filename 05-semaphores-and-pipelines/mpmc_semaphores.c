#include "portable_sem.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

sem_t empty_slots, full_slots, mutex_sem;
int prod_count, cons_count;
int n, items;
int *arr;
int c = 0;
int d = 0;
int tr = 0;

void *producer(void *arg) {
    int id = *(int *)arg;
    while (1) {
        sem_wait(&empty_slots);
        sem_wait(&mutex_sem);

        if (c >= items) {
            /* Cascade wakeup to any remaining blocked producers/consumers */
            sem_post(&empty_slots);
            sem_post(&full_slots);
            sem_post(&mutex_sem);
            break;
        }

        int val = tr++;
        arr[c % n] = val;
        c++;
        printf("%d is written from producer %d\n", val, id);

        sem_post(&full_slots);
        sem_post(&mutex_sem);
    }
    return NULL;
}

void *consumer(void *arg) {
    int id = *(int *)arg;
    while (1) {
        sem_wait(&full_slots);
        sem_wait(&mutex_sem);

        if (d >= items) {
            sem_post(&empty_slots);
            sem_post(&full_slots);
            sem_post(&mutex_sem);
            break;
        }

        int item = arr[d % n];
        d++;
        printf("%d is read from consumer %d\n", item, id);

        sem_post(&empty_slots);
        sem_post(&mutex_sem);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <buffer_size> <num_items> <num_producers> <num_consumers>\n",
                argv[0]);
        return 1;
    }

    n = atoi(argv[1]);
    items = atoi(argv[2]);
    prod_count = atoi(argv[3]);
    cons_count = atoi(argv[4]);

    if (n <= 0 || items < 0 || prod_count <= 0 || cons_count <= 0) {
        fprintf(stderr, "Invalid input values\n");
        return 1;
    }

    arr = malloc((size_t)n * sizeof(int));
    pthread_t *p = malloc((size_t)prod_count * sizeof(pthread_t));
    pthread_t *q = malloc((size_t)cons_count * sizeof(pthread_t));
    int *pa = malloc((size_t)prod_count * sizeof(int));
    int *qa = malloc((size_t)cons_count * sizeof(int));
    if (!arr || !p || !q || !pa || !qa) {
        perror("malloc");
        free(arr); free(p); free(q); free(pa); free(qa);
        return 1;
    }

    sem_init(&empty_slots, 0, (unsigned int)n);
    sem_init(&full_slots, 0, 0);
    sem_init(&mutex_sem, 0, 1);

    for (int i = 0; i < prod_count; i++) {
        pa[i] = i;
        pthread_create(&p[i], NULL, producer, &pa[i]);
    }
    for (int i = 0; i < cons_count; i++) {
        qa[i] = i;
        pthread_create(&q[i], NULL, consumer, &qa[i]);
    }

    for (int i = 0; i < prod_count; i++) {
        pthread_join(p[i], NULL);
    }
    for (int i = 0; i < cons_count; i++) {
        pthread_join(q[i], NULL);
    }

    free(arr);
    free(p);
    free(q);
    free(pa);
    free(qa);
    sem_destroy(&empty_slots);
    sem_destroy(&full_slots);
    sem_destroy(&mutex_sem);
    return 0;
}
