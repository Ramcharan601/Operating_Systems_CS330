/*****************************************************************************
Adapted from LLNL code
******************************************************************************/

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

void *PrintHello(void *threadid)
{
   long taskid;
   taskid = *(long *)threadid;
   printf("Hello from thread %ld\n", taskid);
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Usage: %s <NUM_THREADS>\n", argv[0]);
        return 1;
    }
    int NUM_THREADS=atoi(argv[1]);
    if (NUM_THREADS <= 0) {
        printf("Number of threads must be positive\n");
        return 1;
    }
    pthread_t threads[NUM_THREADS];
    int rc;
    long t;
    long arr[NUM_THREADS];

    for(t=0;t<NUM_THREADS;t++) {
    arr[t]=t;
    printf("Creating thread %ld\n", t);
    rc = pthread_create(&threads[t], NULL, PrintHello, (void *) &arr[t]);

    if (rc) {
        printf("ERROR; return code from pthread_create() is %d\n", rc);
        exit(-1);
        }
    }
    for(int i=0;i<t;i++){
        pthread_join(threads[i],NULL);
    }

    return 0;

}
