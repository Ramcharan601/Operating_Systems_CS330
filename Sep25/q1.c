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

	// COMPLETE
	// take NUM_THREADS as input

 pthread_t threads[NUM_THREADS];
 int rc;
 long t;

 for(t=0;t<NUM_THREADS;t++) {

  printf("Creating thread %ld\n", t);
  rc = pthread_create(&threads[t], NULL, PrintHello, (void *) &t);

  if (rc) {
    printf("ERROR; return code from pthread_create() is %d\n", rc);
    exit(-1);
    }
  }

  return 0;

}
