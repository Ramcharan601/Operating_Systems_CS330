#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    const char *target = (argc >= 2) ? argv[1] : "fork_tree.c";

    printf("hello (pid:%d)\n", (int)getpid());
    pid_t rc = fork();
    if (rc < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    } else if (rc == 0) {
        printf("child (pid:%d) running wc on %s\n", (int)getpid(), target);
        char *myargs[3];
        myargs[0] = strdup("wc");
        myargs[1] = strdup(target);
        myargs[2] = NULL;
        if (!myargs[0] || !myargs[1]) {
            perror("strdup");
            exit(EXIT_FAILURE);
        }
        execvp(myargs[0], myargs);
        perror("execvp");
        free(myargs[0]);
        free(myargs[1]);
        exit(EXIT_FAILURE);
    } else {
        int rc_wait = (int)wait(NULL);
        printf("parent of %d (rc_wait:%d) (pid:%d)\n",
               (int)rc, rc_wait, (int)getpid());
    }

    return 0;
}
