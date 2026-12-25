#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static void
busy_work(int rounds)
{
  volatile int x = 0;
  for (int i = 0; i < rounds; i++) {
    for (int j = 0; j < 200000; j++) {
      x += j;
    }
  }
}

static void
test_priority_order(void)
{
  int prios[3] = {20, 50, 80};
  char *labels[3] = {"LOW", "MED", "HIGH"};

  printf("=== Test 1: Priority Selection Order (run with CPUS=1) ===\n");
  setpriority(0, 90);

  for (int i = 0; i < 3; i++) {
    int pid = fork();
    if (pid < 0) {
      fprintf(2, "priotest: fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      setpriority(0, prios[i]);
      printf("[%d] %s (pid=%d, prio=%d) started\n", uptime(), labels[i],
             getpid(), getpriority(0));
      busy_work(150);
      printf("[%d] %s (pid=%d, prio=%d) finished\n", uptime(), labels[i],
             getpid(), getpriority(0));
      exit(0);
    }
    setpriority(pid, prios[i]);
  }

  for (int i = 0; i < 3; i++)
    wait(0);
}

static void
test_preemption(void)
{
  printf("=== Test 2: Preemption by Higher-Priority Process ===\n");
  setpriority(0, 90);

  int low = fork();
  if (low < 0) {
    fprintf(2, "priotest: fork failed\n");
    exit(1);
  }
  if (low == 0) {
    setpriority(0, 20);
    printf("[%d] LOW  (pid=%d, prio=%d) running long task...\n", uptime(),
           getpid(), getpriority(0));
    busy_work(300);
    printf("[%d] LOW  (pid=%d, prio=%d) finished\n", uptime(), getpid(),
           getpriority(0));
    exit(0);
  }
  setpriority(low, 20);

  // Let LOW start running on the CPU before spawning HIGH.
  pause(3);

  int high = fork();
  if (high < 0) {
    fprintf(2, "priotest: fork failed\n");
    exit(1);
  }
  if (high == 0) {
    setpriority(0, 80);
    printf("[%d] HIGH (pid=%d, prio=%d) arrived and preempted LOW!\n",
           uptime(), getpid(), getpriority(0));
    busy_work(80);
    printf("[%d] HIGH (pid=%d, prio=%d) finished\n", uptime(), getpid(),
           getpriority(0));
    exit(0);
  }
  setpriority(high, 80);

  wait(0);
  wait(0);
}

int
main(int argc, char *argv[])
{
  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("Usage: priotest\n");
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "priotest: invalid arguments\nUsage: priotest\n");
    exit(1);
  }

  test_priority_order();
  test_preemption();
  printf("priotest complete.\n");
  exit(0);
}

