#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void *PrintHello(void *threadid)
{
    long taskid = *(long *)threadid;

    printf("Hello from thread %ld\n", taskid);
    sleep(30);  // Keep each thread alive for 30 seconds

    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Usage: %s <NUM_THREADS>\n", argv[0]);
        return 1;
    }

    int NUM_THREADS = atoi(argv[1]);

    pthread_t threads[NUM_THREADS];
    long arr[NUM_THREADS];

    for (long t = 0; t < NUM_THREADS; t++) {
        arr[t] = t;
        pthread_create(&threads[t], NULL, PrintHello, &arr[t]);
    }

    // Wait for all threads to finish
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("All threads finished\n");
    return 0;
    //Atlast with both the varieties(by keeping the pthread_join and removing the pthread_join) compile and run the code ,and during this open new terminal and run the command (ps -aef -L | grep a.out)
}