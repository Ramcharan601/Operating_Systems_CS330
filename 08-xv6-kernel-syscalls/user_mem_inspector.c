#include "types.h"
#include "stat.h"
#include "user.h"
#include "syscall.h"

int
main(int argc, char *argv[])
{
  (void)argc;
  (void)argv;
  printf(1, "Initial memory of parent: %d\n", getmem());

  int x = getmem();
  printf(1, "%d is the parent memory size\n", x);

  int rc = fork();
  printf(1, "%d\n", rc);

  if (rc == 0) {
    int *b = (int *)malloc(200 * sizeof(int));
    for (int i = 0; i < 200; i++) {
      b[i] = 0;
    }
    int z = getmem();
    printf(1, "%d\n", z);
    while (1) {
    }
  } else {
    sleep(1000);
    int y = getchildmem();
    printf(1, "%d is the child memory size\n", y);
    kill(rc);
    wait();
  }

  exit();
}
