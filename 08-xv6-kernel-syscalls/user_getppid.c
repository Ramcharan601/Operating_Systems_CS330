#include "types.h"
#include "stat.h"
#include "user.h"
#include "syscall.h"

int
main(int argc, char *argv[])
{
  (void)argc;
  (void)argv;
  printf(1, "Simple program is running!\n");
  int ppid = getppid();
  printf(1, "%d\n this is the parent pid\n", ppid);
  exit();
}
