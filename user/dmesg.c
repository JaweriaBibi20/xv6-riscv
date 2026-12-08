#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  static char buf[512];
  int n = dmesg(buf, sizeof(buf) - 1);

  if (n < 0) {
    printf("dmesg: read failed\n");
    exit(1);
  }

  if (n == 0) {
    printf("dmesg: log buffer is empty\n");
    exit(0);
  }

  if (n >= (int)sizeof(buf))
    n = (int)sizeof(buf) - 1;

  buf[n] = '\0';
  write(1, buf, n);
  if (buf[n - 1] != '\n')
    printf("\n");

  exit(0);
}