#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

/* Global variable to demonstrate copy-on-write across forked processes */
int x = 2;

int main(void) {
    const int num_children = 3;
    int rc = 0;

    for (int i = 0; i < num_children; i++) {
        rc = fork();
        if (rc < 0) {
            perror("fork");
            exit(EXIT_FAILURE);
        } else if (rc == 0) {
            x = x + getpid();
            printf("Child PID: %d, PPID: %d, x: %d\n", getpid(), getppid(), x);
            exit(EXIT_SUCCESS);
        }
    }

    for (int i = 0; i < num_children; i++) {
        wait(NULL);
    }

    printf("Parent PID: %d, Goodbye: x: %d\n", getpid(), x);
    return 0;
}
