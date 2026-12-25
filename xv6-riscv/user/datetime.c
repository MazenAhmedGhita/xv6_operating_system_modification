#include "kernel/types.h"
#include "kernel/datetime.h"
#include "user/user.h"

// Print a number with at least two digits.
static void
print2(int n)
{
  if(n < 10)
    printf("0");
  printf("%d", n);
}

int
main(int argc, char *argv[])
{
  struct datetime dt;

  if(argc == 2 && strcmp(argv[1], "?") == 0){
    printf("Usage: datetime     show the date and time (UTC)\n");
    printf("       datetime ?   show this help\n");
    exit(0);
  }
  if(argc != 1){
    fprintf(2, "datetime: invalid arguments, try: datetime ?\n");
    exit(1);
  }

  if(datetime(&dt) < 0){
    fprintf(2, "datetime: system call failed\n");
    exit(1);
  }

  printf("%d-", dt.year);
  print2(dt.month);
  printf("-");
  print2(dt.day);
  printf(" ");
  print2(dt.hour);
  printf(":");
  print2(dt.minute);
  printf(":");
  print2(dt.second);
  printf(" UTC\n");
  exit(0);
}