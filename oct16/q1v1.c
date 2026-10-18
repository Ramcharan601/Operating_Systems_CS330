
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<pthread.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<sys/time.h>
#include<errno.h>

/* Shared mutex and sums */
pthread_mutex_t *lock;
long long sum=0;
long long head_sum=0;
long long tail_sum=0;

/* Input arguments */
int head;
int tail;
int NUM_WRITERS;
int NUM_READERS;
int seed;
int range;
int NUM_ITEMS;

/* Condition variable used to coordinate writers and readers */
pthread_cond_t x;

/* Shared file pointers */
FILE* readptr;
FILE* writeptr;

/* Number of items written and read so far */
int items_written=0;
int items_read=0;

/* Timing variables */
struct timeval start,end;
long long elapsed;

/*
 * Writer thread:
 * Writes numbers to the file one at a time.
 * The mutex ensures that only one writer accesses the shared
 * file and counters at a time.
 */
void* writes(void* arg){
    (void)arg;

    while(1){
        int rc = pthread_mutex_lock(lock);
        if(rc != 0){
            fprintf(stderr,"pthread_mutex_lock: %s\n",strerror(rc));
            exit(EXIT_FAILURE);
        }

        /* Stop when all items have been written */
        if(items_written==NUM_ITEMS){
            pthread_cond_signal(&x);
            pthread_mutex_unlock(lock);
            break;
        }

        /* Generate the next random number */
        int item=rand()%range;

        /* Write the last item without a trailing newline */
        int written;
        if(items_written==NUM_ITEMS-1)
            written=fprintf(writeptr,"%d",item);
        else
            written=fprintf(writeptr,"%d\n",item);

        /* Check whether writing to the file failed */
        if(written < 0){
            perror("fprintf");
            pthread_mutex_unlock(lock);
            exit(EXIT_FAILURE);
        }

        items_written++;

        /* Flush so readers can see the newly written data */
        if(fflush(writeptr)==EOF){
            perror("fflush");
            pthread_mutex_unlock(lock);
            exit(EXIT_FAILURE);
        }

        /* Notify a waiting reader that an item is available */
        pthread_cond_signal(&x);

        pthread_mutex_unlock(lock);
    }

    return NULL;
}

/*
 * Reader thread:
 * Reads numbers from the shared file and computes:
 * 1. Sum of the first 'head' numbers
 * 2. Sum of the last 'tail' numbers
 * 3. Sum of all numbers
 */
void* reads(void* arg){
    (void)arg;

    while(1){
        int rc = pthread_mutex_lock(lock);
        if(rc != 0){
            fprintf(stderr,"pthread_mutex_lock: %s\n",strerror(rc));
            exit(EXIT_FAILURE);
        }

        /* Stop if all items have already been read */
        if(items_read>=NUM_ITEMS){
            pthread_cond_signal(&x);
            pthread_mutex_unlock(lock);
            break;
        }

        /*
         * Wait while no unread item is available.
         * The while loop handles spurious wakeups.
         */
        while(items_read>=items_written){
            rc = pthread_cond_wait(&x,lock);

            if(rc != 0){
                fprintf(stderr,"pthread_cond_wait: %s\n",
                        strerror(rc));
                pthread_mutex_unlock(lock);
                exit(EXIT_FAILURE);
            }
        }

        /* Check again after waking up */
        if(items_read>=NUM_ITEMS){
            pthread_cond_signal(&x);
            pthread_mutex_unlock(lock);
            break;
        }

        size_t size=0;
        char* lineptr=NULL;

        /*
         * getline returns -1 on EOF or a read error.
         * Check this before passing the line to atoi().
         */
        ssize_t len=getline(&lineptr,&size,readptr);

        if(len==-1){
            if(ferror(readptr))
                perror("getline");
            else
                fprintf(stderr,"Unexpected EOF while reading file\n");

            free(lineptr);
            pthread_mutex_unlock(lock);
            exit(EXIT_FAILURE);
        }

        /* Convert the line to an integer */
        int item=atoi(lineptr);
        free(lineptr);

        items_read++;

        /* Add the first 'head' items */
        if(items_read<=head){
            head_sum+=item;

            /* Print the first sum as soon as 'head' items are read */
            if(items_read == head){
                struct timeval end_head;

                if(gettimeofday(&end_head,NULL)==-1){
                    perror("gettimeofday");
                    pthread_mutex_unlock(lock);
                    exit(EXIT_FAILURE);
                }

                elapsed =
                    (end_head.tv_sec-start.tv_sec)*1000000LL
                    + (end_head.tv_usec-start.tv_usec);

                printf("%lld %lld\n",head_sum,elapsed);
            }
        }

        /* Add the last 'tail' items */
        if(items_read>NUM_ITEMS-tail)
            tail_sum+=item;

        /* Add every item to the total sum */
        sum+=item;

        /* Notify waiting threads that the state has changed */
        pthread_cond_signal(&x);

        pthread_mutex_unlock(lock);
    }

    return NULL;
}

int main(int argc,char* argv[]){
    /* Check the number of command-line arguments */
    if(argc!=8){
        fprintf(stderr,
                "Usage: %s w r seed range NUM_ITEMS head tail\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    /* Read command-line arguments */
    NUM_WRITERS=atoi(argv[1]);
    NUM_READERS=atoi(argv[2]);
    seed=atoi(argv[3]);
    range=atoi(argv[4]);
    NUM_ITEMS=atoi(argv[5]);
    head=atoi(argv[6]);
    tail=atoi(argv[7]);

    /* Validate arguments to prevent invalid operations */
    if(NUM_WRITERS<=0 || NUM_READERS<=0 ||
       range<=0 || NUM_ITEMS<=0 ||
       head<0 || head>NUM_ITEMS ||
       tail<0 || tail>NUM_ITEMS){
        fprintf(stderr,"Invalid input arguments\n");
        return EXIT_FAILURE;
    }

    /* Initialize the random number generator */
    srand(seed);

    /* Allocate memory for the mutex */
    lock=(pthread_mutex_t*)malloc(sizeof(pthread_mutex_t));
    if(lock==NULL){
        perror("malloc");
        return EXIT_FAILURE;
    }

    /* Initialize the mutex */
    int rc=pthread_mutex_init(lock,NULL);
    if(rc!=0){
        fprintf(stderr,"pthread_mutex_init: %s\n",strerror(rc));
        free(lock);
        return EXIT_FAILURE;
    }

    /* Initialize the condition variable */
    rc=pthread_cond_init(&x,NULL);
    if(rc!=0){
        fprintf(stderr,"pthread_cond_init: %s\n",strerror(rc));
        pthread_mutex_destroy(lock);
        free(lock);
        return EXIT_FAILURE;
    }

    /* Open the file for writing */
    writeptr=fopen("abc.txt","w");
    if(writeptr==NULL){
        perror("fopen for writing");
        pthread_cond_destroy(&x);
        pthread_mutex_destroy(lock);
        free(lock);
        return EXIT_FAILURE;
    }

    /* Allocate memory for thread IDs */
    pthread_t* writers=(pthread_t*)malloc(
        sizeof(pthread_t)*NUM_WRITERS);
    pthread_t* readers=(pthread_t*)malloc(
        sizeof(pthread_t)*NUM_READERS);

    if(writers==NULL || readers==NULL){
        perror("malloc for thread IDs");
        free(writers);
        free(readers);
        fclose(writeptr);
        pthread_cond_destroy(&x);
        pthread_mutex_destroy(lock);
        free(lock);
        return EXIT_FAILURE;
    }

    /* Record the start time */
    if(gettimeofday(&start,NULL)==-1){
        perror("gettimeofday");
        free(writers);
        free(readers);
        fclose(writeptr);
        pthread_cond_destroy(&x);
        pthread_mutex_destroy(lock);
        free(lock);
        return EXIT_FAILURE;
    }

    /* Create writer threads */
    int writers_created=0;
    for(int i=0;i<NUM_WRITERS;i++){
        rc=pthread_create(&writers[i],NULL,writes,NULL);
        if(rc!=0){
            fprintf(stderr,"pthread_create writer: %s\n",
                    strerror(rc));
            break;
        }
        writers_created++;
    }

    /* If every writer was not created, terminate safely */
    if(writers_created!=NUM_WRITERS){
        exit(EXIT_FAILURE);
    }

    /* Open the same file for reading */
    readptr=fopen("abc.txt","r");
    if(readptr==NULL){
        perror("fopen for reading");
        exit(EXIT_FAILURE);
    }

    /* Create reader threads */
    int readers_created=0;
    for(int i=0;i<NUM_READERS;i++){
        rc=pthread_create(&readers[i],NULL,reads,NULL);
        if(rc!=0){
            fprintf(stderr,"pthread_create reader: %s\n",
                    strerror(rc));
            break;
        }
        readers_created++;
    }

    if(readers_created!=NUM_READERS){
        exit(EXIT_FAILURE);
    }

    /* Wait for all writer threads */
    for(int i=0;i<NUM_WRITERS;i++){
        rc=pthread_join(writers[i],NULL);
        if(rc!=0){
            fprintf(stderr,"pthread_join writer: %s\n",
                    strerror(rc));
            exit(EXIT_FAILURE);
        }
    }

    /* Wait for all reader threads */
    for(int i=0;i<NUM_READERS;i++){
        rc=pthread_join(readers[i],NULL);
        if(rc!=0){
            fprintf(stderr,"pthread_join reader: %s\n",
                    strerror(rc));
            exit(EXIT_FAILURE);
        }
    }

    /* Print tail sum and total sum */
    printf("%lld\n",tail_sum);
    printf("%lld\n",sum);

    /* Release allocated memory and system resources */
    free(writers);
    free(readers);

    if(fclose(readptr)==EOF)
        perror("fclose readptr");

    if(fclose(writeptr)==EOF)
        perror("fclose writeptr");

    rc=pthread_cond_destroy(&x);
    if(rc!=0)
        fprintf(stderr,"pthread_cond_destroy: %s\n",strerror(rc));

    rc=pthread_mutex_destroy(lock);
    if(rc!=0)
        fprintf(stderr,"pthread_mutex_destroy: %s\n",strerror(rc));

    free(lock);

    return 0;
}
