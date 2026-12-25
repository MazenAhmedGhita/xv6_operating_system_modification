#include "kernel/types.h"
#include "user/user.h"

#define NUM_CHILDREN 4

static void
busy_work(int weight)
{
  volatile uint64 sum = 0;
  uint64 limit = (uint64)weight * 25000000ULL;
  for (uint64 i = 0; i < limit; i++) {
    sum += i;
  }
  (void)sum;
}

int
main(int argc, char *argv[])
{
  int i;

  (void)argc;
  (void)argv;

  printf("FCFS test starting (parent pid=%d, tick=%d)\n", getpid(), uptime());

  for (i = 0; i < NUM_CHILDREN; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("fcfstest: fork failed at child %d\n", i);
      exit(1);
    }
    if (pid == 0) {
      int mypid = getpid();
      // Earlier children are given heavier CPU work to prove they are not
      // preempted by shorter children created later.
      int weight = NUM_CHILDREN - i;
      printf("Child %d (pid=%d) STARTED at tick %d (work=%d)\n",
             i, mypid, uptime(), weight);
      busy_work(weight);
      printf("Child %d (pid=%d) FINISHED at tick %d\n",
             i, mypid, uptime());
      exit(0);
    }
  }

  for (i = 0; i < NUM_CHILDREN; i++) {
    wait(0);
  }

  printf("FCFS test completed at tick %d\n", uptime());
  exit(0);
}
