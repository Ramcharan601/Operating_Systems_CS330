#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <pthread.h>
#include <sys/time.h>
#include <unistd.h>

int n, NUM_ITEMS;
int head;
int tail;

// volatile prevents the compiler from optimizing away the busy-wait loops
volatile int flag[2] = {0, 0};
volatile int turn = 0;
volatile int count = 0;

int* buff;
pthread_mutex_t* lock;

// =======================================================================
// PART A: NO SYNCHRONIZATION (Intentionally causes race conditions)
// =======================================================================
void* prod_a(void* arg){
    for(int i=1; i<=NUM_ITEMS; i++){
        while(count == n); // Busy wait if buffer is full
        buff[head] = i;
        head = (head + 1) % n;
        count++; // RACE CONDITION: No lock protecting count
    }
    return NULL;
}

void* cons_a(void* arg){
     FILE* x = (FILE*) arg;
     for(int i=1; i<=NUM_ITEMS; i++){
        while(count == 0); // Busy wait if buffer is empty
        int item = buff[tail];
        tail = (tail + 1) % n;
        count--; // RACE CONDITION: No lock protecting count
        fprintf(x, "%d\n", item);
     }
     return NULL;
}

// =======================================================================
// PART B: MUTEX LOCKS
// =======================================================================
void* prod_b(void* arg){
    for(int i=1; i<=NUM_ITEMS; i++){
        while(count == n); // Wait for space
      
        pthread_mutex_lock(lock); // Enter critical section
        buff[head] = i;
        head = (head + 1) % n;
        count++;
        pthread_mutex_unlock(lock); // Exit critical section
    }
    return NULL;
}

void* cons_b(void* arg){
     FILE* x = (FILE*) arg;
     for(int i=1; i<=NUM_ITEMS; i++){
        while(count == 0); // Wait for items
       
        pthread_mutex_lock(lock); // Enter critical section
        int item = buff[tail];
        tail = (tail + 1) % n; 
        count--;
        pthread_mutex_unlock(lock); // Exit critical section
       
        fprintf(x, "%d\n", item); // I/O done outside lock for better performance
     }
     return NULL;
}

// =======================================================================
// PART C: PETERSON'S ALGORITHM (Software-based synchronization)
// =======================================================================
void* prod_c(void* arg){
    int id = 0;
    int other = 1;
    for(int i=1; i<=NUM_ITEMS; i++){
        while(count == n);
     
        // Peterson's lock entry
        flag[id] = 1;
        turn = other;
        __sync_synchronize(); // Memory barrier prevents instruction reordering
        while(flag[other] && turn == other);
        
        // Critical section
        buff[head] = i;
        head = (head + 1) % n;
        count++;
        
        // Peterson's lock exit
        flag[id] = 0;
    }
    return NULL;
}

void* cons_c(void* arg){
     int id = 1;
     int other = 0;
     FILE* x = (FILE*) arg;
     for(int i=1; i<=NUM_ITEMS; i++){
        while(count == 0);
       
        // Peterson's lock entry
        flag[id] = 1;
        turn = other;
        __sync_synchronize();
        while(flag[other] && turn == other);
        
        // Critical section
        int item = buff[tail];
        tail = (tail + 1) % n;
        count--;
        
        // Peterson's lock exit
        flag[id] = 0;
        
        fprintf(x, "%d\n", item);
     }
     return NULL;
}

// =======================================================================
// MAIN ROUTINE
// =======================================================================
int main(int argc, char* argv[]){
    struct timeval tp_start, tp_end;
    
    // ERROR HANDLING: Check command line arguments
    if (argc != 3) {
        fprintf(stderr, "usage: ./a.out <buffer_size> <num_items>\n");
        exit(EXIT_FAILURE);
    }
    
    n = atoi(argv[1]);
    NUM_ITEMS = atoi(argv[2]);
    
    // ERROR HANDLING: Check malloc
    buff = (int*)malloc(n * sizeof(int));
    if (buff == NULL) {
        perror("Failed to allocate buffer");
        exit(EXIT_FAILURE);
    }
   
    // --- RUN PART A ---
    flag[0] = 0; flag[1] = 0;
    head = 0; tail = 0; count = 0;
    
    // ERROR HANDLING: Check file opening
    FILE* fp = fopen("output-a.txt", "w");
    if (fp == NULL) { perror("Failed to open output-a.txt"); exit(EXIT_FAILURE); }
    
    gettimeofday(&tp_start, NULL);
    pthread_t p1, p2;
    pthread_create(&p1, NULL, prod_a, NULL);
    pthread_create(&p2, NULL, cons_a, (void*)fp);
    
    // Note: If NUM_ITEMS is large, Part A will likely deadlock due to lost 
    // count updates. You may need to comment out these joins to test B and C.
    pthread_join(p1, NULL);
    pthread_join(p2, NULL);
    
    gettimeofday(&tp_end, NULL);
    printf("%d %ld\n", count, tp_end.tv_sec*1000000 + tp_end.tv_usec - (tp_start.tv_sec*1000000 + tp_start.tv_usec));

    // --- RUN PART B ---
    flag[0] = 0; flag[1] = 0;
    head = 0; tail = 0; count = 0;
    
    lock = (pthread_mutex_t*)malloc(sizeof(pthread_mutex_t));
    if (lock == NULL) { perror("Failed to allocate lock"); exit(EXIT_FAILURE); }
    pthread_mutex_init(lock, NULL);
    
    FILE* fp1 = fopen("output-b.txt", "w");
    if (fp1 == NULL) { perror("Failed to open output-b.txt"); exit(EXIT_FAILURE); }
    
    gettimeofday(&tp_start, NULL);
    pthread_t q1, q2;
    pthread_create(&q1, NULL, prod_b, NULL);
    pthread_create(&q2, NULL, cons_b, (void*)fp1);
    pthread_join(q1, NULL);
    pthread_join(q2, NULL);
    gettimeofday(&tp_end, NULL);
    
    printf("%d %ld\n", count, tp_end.tv_sec*1000000 + tp_end.tv_usec - (tp_start.tv_sec*1000000 + tp_start.tv_usec));
    pthread_mutex_destroy(lock); // Cleanup mutex

    // --- RUN PART C ---
    flag[0] = 0; flag[1] = 0;
    head = 0; tail = 0; count = 0;
    
    FILE* fp2 = fopen("output-c.txt", "w");
    if (fp2 == NULL) { perror("Failed to open output-c.txt"); exit(EXIT_FAILURE); }
    
    gettimeofday(&tp_start, NULL);
    pthread_t r1, r2;
    pthread_create(&r1, NULL, prod_c, NULL);
    pthread_create(&r2, NULL, cons_c, (void*)fp2);
    pthread_join(r1, NULL);
    pthread_join(r2, NULL);
    gettimeofday(&tp_end, NULL);
    
    printf("%d %ld\n", count, tp_end.tv_sec*1000000 + tp_end.tv_usec - (tp_start.tv_sec*1000000 + tp_start.tv_usec));
    
    // Clean up resources
    fclose(fp);
    fclose(fp1);
    fclose(fp2);
    free(buff);
    free(lock);
    
    return 0;
}