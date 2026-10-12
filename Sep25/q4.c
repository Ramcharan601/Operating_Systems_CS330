#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>

int *p;
int n;

void* work (void *arg)
{
   int i;
   // print the address of the shared variable and check
   for (i=0; i<n; i++) 
	   *p = *p + 1;
   return NULL;
}

int main (int argc, char *argv[])
{
   struct timeval tp_start, tp_end;

   if (argc != 2) {
      fprintf(stderr, "usage: ./a.out <value>\n");
      exit(1);
   }
   n = atoi(argv[1]);
   p = (int*)malloc(sizeof(int));
   assert(p != NULL);
   printf("(%d) address pointed to by p: %p\n", getpid(), p);
   *p = 0;
   pthread_t p1, p2;

   gettimeofday(&tp_start, NULL);
   pthread_create(&p1, NULL, work, NULL);
   pthread_create(&p2, NULL, work, NULL);
   pthread_join(p1, NULL);
   pthread_join(p2, NULL);
   gettimeofday(&tp_end, NULL);
   
   printf("Final value : %d, Time: %ld microseconds\n", *p, tp_end.tv_sec*1000000+tp_end.tv_usec - (tp_start.tv_sec*1000000+tp_start.tv_usec));

   return 0;
}

