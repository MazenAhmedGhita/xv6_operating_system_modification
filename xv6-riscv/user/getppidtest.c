#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("Usage: getppidtest\n");
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "getppidtest: invalid arguments\nUsage: getppidtest\n");
    exit(1);
  }

  int parent_pid = getpid();
  int parent_ppid = getppid();
  printf("Parent: pid=%d ppid=%d\n", parent_pid, parent_ppid);

  int pid = fork();
  if (pid < 0) {
    fprintf(2, "getppidtest: fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    int child_pid = getpid();
    int child_ppid = getppid();
    printf("Child:  pid=%d ppid=%d\n", child_pid, child_ppid);
    if (child_ppid == parent_pid) {
      printf("getppid test PASSED\n");
      exit(0);
    } else {
      printf("getppid test FAILED (expected ppid=%d, got %d)\n", parent_pid, child_ppid);
      exit(1);
    }
  } else {
    int status = 0;
    wait(&status);
    exit(status);
  }
}

