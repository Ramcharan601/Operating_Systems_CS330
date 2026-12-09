#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define NUM_THREADS 8

static const char *messages[NUM_THREADS] = {
    "English: Hello World!",
    "French: Bonjour, le monde!",
    "Spanish: Hola al mundo",
    "Klingon: Nuq neH!",
    "German: Guten Tag, Welt!",
    "Russian: Zdravstvuy, mir!",
    "Japan: Sekai e konnichiwa!",
    "Latin: Orbis, te saluto!"
};

void *PrintHello(void *threadid) {
    long taskid = *(long *)threadid;
    printf("Thread %ld: %s\n", taskid, messages[taskid]);
    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    long taskids[NUM_THREADS];

    for (int t = 0; t < NUM_THREADS; t++) {
        taskids[t] = t;
        printf("Creating thread %d\n", t);
        int rc = pthread_create(&threads[t], NULL, PrintHello, &taskids[t]);
        if (rc) {
            fprintf(stderr, "ERROR; pthread_create() returned %d\n", rc);
            return 1;
        }
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        int rc = pthread_join(threads[i], NULL);
        if (rc) {
            fprintf(stderr, "ERROR; pthread_join() returned %d\n", rc);
            return 1;
        }
    }

    return 0;
}
