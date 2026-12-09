#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int x = 1;

int main(void) {
    /* Child 1 forked */
    pid_t rc1 = fork();
    if (rc1 < 0) {
        perror("fork rc1");
        exit(EXIT_FAILURE);
    }

    /* Child 2 (from parent) and Grandchild 1 (from Child 1) forked */
    pid_t rc2 = fork();
    if (rc2 < 0) {
        perror("fork rc2");
        exit(EXIT_FAILURE);
    }

    if (rc1 == 0) {
        x = x + getpid();
        printf("Child 1 or Grandchild 1 PID: %d, x: %d\n", getpid(), x);
    }

    if (rc2 > 0) {
        printf("Parent or Child 1 PID: %d, PPID: %d, x: %d\n",
               getpid(), getppid(), x);
    } else {
        printf("Child 2 or Grandchild 1 PID: %d, PPID: %d, x: %d\n",
               getpid(), getppid(), x);
    }

    /* Wait for all direct children of the current process */
    while (wait(NULL) > 0) {
    }

    return 0;
}
