#ifndef PORTABLE_SEM_H
#define PORTABLE_SEM_H

/*
 * Portable POSIX-style counting semaphore header.
 * Uses native <semaphore.h> on Linux/BSD/other POSIX systems, and a
 * pthread mutex + condition variable implementation on macOS where
 * unnamed sem_init()/sem_destroy() are deprecated and return ENOSYS.
 */

#ifdef __APPLE__

#include <errno.h>
#include <pthread.h>

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    unsigned int count;
} portable_sem_t;

#define sem_t portable_sem_t

static inline int sem_init(sem_t *sem, int pshared, unsigned int value) {
    (void)pshared;
    if (!sem) {
        errno = EINVAL;
        return -1;
    }
    if (pthread_mutex_init(&sem->mutex, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&sem->cond, NULL) != 0) {
        pthread_mutex_destroy(&sem->mutex);
        return -1;
    }
    sem->count = value;
    return 0;
}

static inline int sem_wait(sem_t *sem) {
    if (!sem) {
        errno = EINVAL;
        return -1;
    }
    pthread_mutex_lock(&sem->mutex);
    while (sem->count == 0) {
        pthread_cond_wait(&sem->cond, &sem->mutex);
    }
    sem->count--;
    pthread_mutex_unlock(&sem->mutex);
    return 0;
}

static inline int sem_post(sem_t *sem) {
    if (!sem) {
        errno = EINVAL;
        return -1;
    }
    pthread_mutex_lock(&sem->mutex);
    sem->count++;
    pthread_cond_signal(&sem->cond);
    pthread_mutex_unlock(&sem->mutex);
    return 0;
}

static inline int sem_destroy(sem_t *sem) {
    if (!sem) {
        errno = EINVAL;
        return -1;
    }
    pthread_cond_destroy(&sem->cond);
    pthread_mutex_destroy(&sem->mutex);
    return 0;
}

#else
#include <semaphore.h>
#endif

#endif /* PORTABLE_SEM_H */
