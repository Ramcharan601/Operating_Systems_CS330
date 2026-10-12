/******************************************************************************
* FILE: hello_arg1.c
* DESCRIPTION:
*   A "hello world" Pthreads program which demonstrates one safe way
*   to pass arguments to threads during thread creation.
* AUTHOR: Blaise Barney
* LAST REVISED: 08/04/15
******************************************************************************/
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#define NUM_THREADS	8

char *messages[NUM_THREADS];

// Output of the code: the 8 threads should print the 8 messages
// Add the CPU core information in the print statement of PrintHello function (check last lab notes)

void *PrintHello(void *threadid)
{
   long taskid;

   taskid = *(long*)threadid;
   printf("Thread %ld: %s\n", taskid, messages[taskid]);
}

int main(int argc, char *argv[])
{

 pthread_t threads[NUM_THREADS];
 long int taskids[NUM_THREADS];
 int rc, t;

 messages[0] = "English: Hello World!";
 messages[1] = "French: Bonjour, le monde!";
 messages[2] = "Spanish: Hola al mundo";
 messages[3] = "Klingon: Nuq neH!";
 messages[4] = "German: Guten Tag, Welt!"; 
 messages[5] = "Russian: Zdravstvuy, mir!";
 messages[6] = "Japan: Sekai e konnichiwa!";
 messages[7] = "Latin: Orbis, te saluto!";

 for(t=0;t<NUM_THREADS;t++) {
  taskids[t] = t;

  printf("Creating thread %d\n", t);
  // create threads
  int rc=pthread_create(&threads[t],NULL,PrintHello,&taskids[t]);
  //
  if (rc) {
    printf("ERROR; return code from pthread_create() is %d\n", rc);
    exit(-1);
    }
 }

 // Complete
   for(int i=0;i<NUM_THREADS;i++){
    int rc=pthread_join(threads[i],NULL);
    if (rc) {
        printf("ERROR; return code from pthread_join() is %d\n", rc);
        exit(-1);
    }
   }
}
