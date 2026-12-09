#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

#define UNSYNC_SPIN_LIMIT 50000000L

int n, NUM_ITEMS;
int head = 0;
int tail = 0;

volatile int flag[2] = {0, 0};
volatile int turn = 0;
volatile int count = 0;
volatile int unsync_aborted = 0;

int *buff;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

/* =======================================================================
 * PART A: NO SYNCHRONIZATION (Demonstrates race conditions / lost updates)
 * ======================================================================= */
void *prod_a(void *arg) {
    (void)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        long spins = 0;
        while (count == n) {
            if (++spins > UNSYNC_SPIN_LIMIT) {
                unsync_aborted = 1;
                return NULL;
            }
        }
        buff[head] = i;
        head = (head + 1) % n;
        count++;
    }
    return NULL;
}

void *cons_a(void *arg) {
    FILE *x = (FILE *)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        long spins = 0;
        while (count == 0) {
            if (++spins > UNSYNC_SPIN_LIMIT) {
                unsync_aborted = 1;
                return NULL;
            }
        }
        int item = buff[tail];
        tail = (tail + 1) % n;
        count--;
        fprintf(x, "%d\n", item);
    }
    return NULL;
}

/* =======================================================================
 * PART B: PTHREAD MUTEX LOCKS
 * ======================================================================= */
void *prod_b(void *arg) {
    (void)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        while (count == n) {
        }
        pthread_mutex_lock(&lock);
        buff[head] = i;
        head = (head + 1) % n;
        count++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void *cons_b(void *arg) {
    FILE *x = (FILE *)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        while (count == 0) {
        }
        pthread_mutex_lock(&lock);
        int item = buff[tail];
        tail = (tail + 1) % n;
        count--;
        pthread_mutex_unlock(&lock);

        fprintf(x, "%d\n", item);
    }
    return NULL;
}

/* =======================================================================
 * PART C: PETERSON'S ALGORITHM (Software-based mutual exclusion)
 * ======================================================================= */
void *prod_c(void *arg) {
    (void)arg;
    const int id = 0;
    const int other = 1;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        while (count == n) {
        }

        flag[id] = 1;
        turn = other;
        __sync_synchronize();
        while (flag[other] && turn == other) {
        }

        buff[head] = i;
        head = (head + 1) % n;
        count++;

        flag[id] = 0;
    }
    return NULL;
}

void *cons_c(void *arg) {
    const int id = 1;
    const int other = 0;
    FILE *x = (FILE *)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        while (count == 0) {
        }

        flag[id] = 1;
        turn = other;
        __sync_synchronize();
        while (flag[other] && turn == other) {
        }

        int item = buff[tail];
        tail = (tail + 1) % n;
        count--;

        flag[id] = 0;
        fprintf(x, "%d\n", item);
    }
    return NULL;
}

static long elapsed_us(struct timeval s, struct timeval e) {
    return (e.tv_sec - s.tv_sec) * 1000000L + (e.tv_usec - s.tv_usec);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <buffer_size> <num_items>\n", argv[0]);
        return EXIT_FAILURE;
    }

    n = atoi(argv[1]);
    NUM_ITEMS = atoi(argv[2]);
    if (n <= 0 || NUM_ITEMS <= 0) {
        fprintf(stderr, "Error: buffer_size and num_items must be positive\n");
        return EXIT_FAILURE;
    }

    buff = malloc((size_t)n * sizeof(int));
    if (buff == NULL) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    struct timeval tp_start, tp_end;
    pthread_t t_prod, t_cons;

    /* Part A: Unsynchronized */
    head = 0;
    tail = 0;
    count = 0;
    unsync_aborted = 0;
    FILE *fp_a = fopen("output_a.txt", "w");
    if (!fp_a) { perror("fopen"); free(buff); return EXIT_FAILURE; }

    gettimeofday(&tp_start, NULL);
    pthread_create(&t_prod, NULL, prod_a, NULL);
    pthread_create(&t_cons, NULL, cons_a, fp_a);
    pthread_join(t_prod, NULL);
    pthread_join(t_cons, NULL);
    gettimeofday(&tp_end, NULL);
    fclose(fp_a);
    printf("Part A (No Sync)   - count: %d, time: %ld us%s\n",
           count, elapsed_us(tp_start, tp_end),
           unsync_aborted ? " [aborted due to race deadlock]" : "");

    /* Part B: Mutex */
    head = 0;
    tail = 0;
    count = 0;
    FILE *fp_b = fopen("output_b.txt", "w");
    if (!fp_b) { perror("fopen"); free(buff); return EXIT_FAILURE; }

    gettimeofday(&tp_start, NULL);
    pthread_create(&t_prod, NULL, prod_b, NULL);
    pthread_create(&t_cons, NULL, cons_b, fp_b);
    pthread_join(t_prod, NULL);
    pthread_join(t_cons, NULL);
    gettimeofday(&tp_end, NULL);
    fclose(fp_b);
    printf("Part B (Mutex)     - count: %d, time: %ld us\n",
           count, elapsed_us(tp_start, tp_end));

    /* Part C: Peterson's Lock */
    flag[0] = 0;
    flag[1] = 0;
    turn = 0;
    head = 0;
    tail = 0;
    count = 0;
    FILE *fp_c = fopen("output_c.txt", "w");
    if (!fp_c) { perror("fopen"); free(buff); return EXIT_FAILURE; }

    gettimeofday(&tp_start, NULL);
    pthread_create(&t_prod, NULL, prod_c, NULL);
    pthread_create(&t_cons, NULL, cons_c, fp_c);
    pthread_join(t_prod, NULL);
    pthread_join(t_cons, NULL);
    gettimeofday(&tp_end, NULL);
    fclose(fp_c);
    printf("Part C (Peterson)  - count: %d, time: %ld us\n",
           count, elapsed_us(tp_start, tp_end));

    pthread_mutex_destroy(&lock);
    free(buff);
    return 0;
}
