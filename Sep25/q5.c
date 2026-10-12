
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

int n;
int t;

long long int *sum;
long long int sum2 = 0;

// Structure to pass the thread ID and mutex to each thread
typedef struct {
    int id;
    pthread_mutex_t *lock;
} my_arg;


// Method 1: Each thread calculates its own partial sum
void *runner1(void *arg)
{
    int taskid = *(int *)arg;

    // Calculate the range assigned to this thread
    int lower = taskid * (n / t);
    int upper = 0;

    sum[taskid] = 0;

    // The last thread handles any remaining numbers
    if (taskid == t - 1)
        upper = n;
    else
        upper = lower + (n / t);

    // Calculate the partial sum for this thread
    for (int j = lower + 1; j <= upper; j++) {
        sum[taskid] += j;
    }

    return NULL;
}


// Method 2: All threads update one shared sum using a mutex
void *runner2(void *arg)
{
    my_arg *x = (my_arg *)arg;

    pthread_mutex_t *curr_lock = x->lock;
    int taskid = x->id;

    // Calculate the range assigned to this thread
    int lower = taskid * (n / t);
    int upper = 0;

    // The last thread handles any remaining numbers
    if (taskid == t - 1)
        upper = n;
    else
        upper = lower + (n / t);

    // Add each number to the shared sum safely
    for (int j = lower + 1; j <= upper; j++) {
        pthread_mutex_lock(curr_lock);
        sum2 += j;
        pthread_mutex_unlock(curr_lock);
    }

    return NULL;
}


int main(int argc, char *argv[])
{
    // Check whether N and t were provided
    if (argc != 3) {
        printf("Usage: %s N t\n", argv[0]);
        return 1;
    }

    struct timeval tp_start, tp_end;

    // Read N and the number of threads
    n = atoi(argv[1]);
    t = atoi(argv[2]);

    if (n < 0 || t <= 0) {
        printf("N must be non-negative and t must be positive\n");
        return 1;
    }

    // Allocate memory for the partial sums
    sum = calloc(t, sizeof(long long int));

    if (sum == NULL) {
        perror("calloc");
        return 1;
    }


    // ==========================================
    // METHOD 1: SUM ARRAY (WITHOUT LOCK)
    // ==========================================

    gettimeofday(&tp_start, NULL);

    int idx[t];
    pthread_t workers1[t];

    // Create t worker threads
    for (int i = 0; i < t; i++) {
        idx[i] = i;

        int rc = pthread_create(
            &workers1[i], NULL, runner1, &idx[i]
        );

        if (rc != 0) {
            printf("ERROR: pthread_create returned %d\n", rc);
            exit(-1);
        }
    }

    // Wait for all worker threads to finish
    for (int i = 0; i < t; i++) {
        int rc = pthread_join(workers1[i], NULL);

        if (rc != 0) {
            printf("ERROR: pthread_join returned %d\n", rc);
            exit(-1);
        }
    }

    // Combine the partial sums calculated by each thread
    long long int total_sum = 0;

    for (int i = 0; i < t; i++) {
        total_sum += sum[i];
    }

    printf("Without Lock: %lld\n", total_sum);

    gettimeofday(&tp_end, NULL);

    // Calculate and print elapsed time
    printf("Time: %ld microseconds\n",
        (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
        (tp_end.tv_usec - tp_start.tv_usec));


    // ==========================================
    // METHOD 2: SHARED SUM (WITH LOCK)
    // ==========================================

    sum2 = 0;

    gettimeofday(&tp_start, NULL);

    my_arg p[t];
    pthread_t workers2[t];

    // Initialize a mutex shared by all worker threads
    pthread_mutex_t *lock2 =
        (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));

    if (lock2 == NULL) {
        perror("malloc");
        free(sum);
        return 1;
    }

    int rc = pthread_mutex_init(lock2, NULL);

    if (rc != 0) {
        printf("ERROR: pthread_mutex_init returned %d\n", rc);
        free(lock2);
        free(sum);
        return 1;
    }

    // Create t worker threads and pass each its ID and mutex
    for (int i = 0; i < t; i++) {
        p[i].id = i;
        p[i].lock = lock2;

        rc = pthread_create(
            &workers2[i], NULL, runner2, &p[i]
        );

        if (rc != 0) {
            printf("ERROR: pthread_create returned %d\n", rc);
            exit(-1);
        }
    }

    // Wait for all worker threads to finish
    for (int i = 0; i < t; i++) {
        rc = pthread_join(workers2[i], NULL);

        if (rc != 0) {
            printf("ERROR: pthread_join returned %d\n", rc);
            exit(-1);
        }
    }

    printf("With Lock: %lld\n", sum2);

    gettimeofday(&tp_end, NULL);

    // Calculate and print elapsed time
    printf("Time: %ld microseconds\n",
        (tp_end.tv_sec - tp_start.tv_sec) * 1000000L +
        (tp_end.tv_usec - tp_start.tv_usec));


    // Release allocated resources
    pthread_mutex_destroy(lock2);
    free(lock2);
    free(sum);

    return 0;
}
