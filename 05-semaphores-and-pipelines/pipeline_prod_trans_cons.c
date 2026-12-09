#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

int n, k, l;
int prod, cons, trans;

int *buf1;
int *buf2;
int cnt1 = 0, cnt2 = 0;
int in1 = 0, out1 = 0;
int in2 = 0, out2 = 0;

FILE *fp;

/* Locks and condition variables for Stage 1 -> Stage 2 (buf1) */
pthread_mutex_t l1 = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t buf1_not_empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t buf1_not_full = PTHREAD_COND_INITIALIZER;

/* Locks and condition variables for Stage 2 -> Stage 3 (buf2) */
pthread_mutex_t l2 = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t buf2_not_full = PTHREAD_COND_INITIALIZER;
pthread_cond_t buf2_not_empty = PTHREAD_COND_INITIALIZER;

int num_write = 0;
int num_trans = 0;
int num_read = 0;
int tr = 1;

void *producer(void *arg) {
    (void)arg;
    while (1) {
        pthread_mutex_lock(&l1);

        while (cnt1 == k && num_write < n) {
            pthread_cond_wait(&buf1_not_full, &l1);
        }

        if (num_write >= n) {
            pthread_cond_broadcast(&buf1_not_full);
            pthread_cond_broadcast(&buf1_not_empty);
            pthread_mutex_unlock(&l1);
            break;
        }

        int item = tr++;
        buf1[in1 % k] = item;
        in1++;
        num_write++;
        cnt1++;

        pthread_cond_signal(&buf1_not_empty);
        pthread_mutex_unlock(&l1);
    }
    return NULL;
}

void *transformer(void *arg) {
    (void)arg;
    while (1) {
        /* Read from buf1 */
        pthread_mutex_lock(&l1);
        while (cnt1 == 0 && num_trans < n) {
            pthread_cond_wait(&buf1_not_empty, &l1);
        }

        if (num_trans >= n) {
            pthread_cond_broadcast(&buf1_not_empty);
            pthread_mutex_unlock(&l1);

            pthread_mutex_lock(&l2);
            pthread_cond_broadcast(&buf2_not_empty);
            pthread_mutex_unlock(&l2);
            break;
        }

        int item = buf1[out1 % k];
        out1++;
        num_trans++;
        cnt1--;

        pthread_cond_signal(&buf1_not_full);
        pthread_mutex_unlock(&l1);

        /* Transform stage */
        item *= 10;

        /* Write to buf2 */
        pthread_mutex_lock(&l2);
        while (cnt2 == l) {
            pthread_cond_wait(&buf2_not_full, &l2);
        }

        buf2[in2 % l] = item;
        in2++;
        cnt2++;

        pthread_cond_signal(&buf2_not_empty);
        pthread_mutex_unlock(&l2);
    }
    return NULL;
}

void *consumer(void *arg) {
    (void)arg;
    while (1) {
        pthread_mutex_lock(&l2);

        while (cnt2 == 0 && num_read < n) {
            pthread_cond_wait(&buf2_not_empty, &l2);
        }

        if (num_read >= n) {
            pthread_cond_broadcast(&buf2_not_empty);
            pthread_mutex_unlock(&l2);
            break;
        }

        int item = buf2[out2 % l];
        out2++;
        num_read++;
        cnt2--;

        fprintf(fp, "Consumer read %d\n", item);

        pthread_cond_signal(&buf2_not_full);
        pthread_mutex_unlock(&l2);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 7) {
        fprintf(stderr, "Usage: %s <num_items> <buf1_cap> <buf2_cap> <producers> <consumers> <transformers>\n",
                argv[0]);
        return 1;
    }

    n = atoi(argv[1]);
    k = atoi(argv[2]);
    l = atoi(argv[3]);
    prod = atoi(argv[4]);
    cons = atoi(argv[5]);
    trans = atoi(argv[6]);

    if (n < 0 || k <= 0 || l <= 0 || prod <= 0 || cons <= 0 || trans <= 0) {
        fprintf(stderr, "Invalid input values\n");
        return 1;
    }

    fp = fopen("pipeline_output.txt", "w");
    if (!fp) {
        perror("fopen");
        return 1;
    }

    buf1 = malloc((size_t)k * sizeof(int));
    buf2 = malloc((size_t)l * sizeof(int));
    pthread_t *pid = malloc((size_t)prod * sizeof(pthread_t));
    pthread_t *cid = malloc((size_t)cons * sizeof(pthread_t));
    pthread_t *tid = malloc((size_t)trans * sizeof(pthread_t));
    if (!buf1 || !buf2 || !pid || !cid || !tid) {
        perror("malloc");
        fclose(fp);
        free(buf1); free(buf2); free(pid); free(cid); free(tid);
        return 1;
    }

    for (int i = 0; i < prod; i++) pthread_create(&pid[i], NULL, producer, NULL);
    for (int i = 0; i < trans; i++) pthread_create(&tid[i], NULL, transformer, NULL);
    for (int i = 0; i < cons; i++) pthread_create(&cid[i], NULL, consumer, NULL);

    for (int i = 0; i < prod; i++) pthread_join(pid[i], NULL);
    for (int i = 0; i < trans; i++) pthread_join(tid[i], NULL);
    for (int i = 0; i < cons; i++) pthread_join(cid[i], NULL);

    printf("Pipeline processed %d items -> pipeline_output.txt\n", num_read);

    fclose(fp);
    free(buf1);
    free(buf2);
    free(pid);
    free(cid);
    free(tid);
    pthread_mutex_destroy(&l1);
    pthread_mutex_destroy(&l2);
    pthread_cond_destroy(&buf1_not_empty);
    pthread_cond_destroy(&buf1_not_full);
    pthread_cond_destroy(&buf2_not_empty);
    pthread_cond_destroy(&buf2_not_full);
    return 0;
}
