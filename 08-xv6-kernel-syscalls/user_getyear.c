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
  int y = year();
  printf(1, "%d\n this is your year\n", y);
  exit();
}
