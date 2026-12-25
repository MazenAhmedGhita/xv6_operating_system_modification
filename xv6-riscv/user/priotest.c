#include "kernel/types.h"
#include "user/user.h"

static void
busy_work(int weight)
{
  volatile uint64 sum = 0;
  uint64 limit = (uint64)weight * 20000000ULL;
  for (uint64 i = 0; i < limit; i++) {
    sum += i;
  }
  (void)sum;
}

static void
test_priority_order(void)
{
  // Fork in reverse priority order: Low (5), Med (15), High (30).
  // Under Priority scheduling (CPUS=1), High must run and finish first,
  // then Med, then Low.
  int prios[3] = {5, 15, 30};
  const char *labels[3] = {"Low", "Med", "High"};
  int i;

  printf("\n=== Test 1: Priority Selection Order (Higher value = Higher priority) ===\n");

  for (i = 0; i < 3; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("priotest: fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      setpriority(0, prios[i]);
      // Pause briefly so all 3 children become RUNNABLE together with
      // their assigned priorities already applied.
      pause(2);
      printf("  [%s | prio=%d | pid=%d] STARTED at tick %d\n",
             labels[i], getpriority(0), getpid(), uptime());
      busy_work(2);
      printf("  [%s | prio=%d | pid=%d] FINISHED at tick %d\n",
             labels[i], getpriority(0), getpid(), uptime());
      exit(0);
    }
    setpriority(pid, prios[i]);
  }

  for (i = 0; i < 3; i++) {
    wait(0);
  }
}

static void
test_preemption(void)
{
  int pid_low, pid_high;

  printf("\n=== Test 2: Preemption by Newly Runnable Higher-Priority Process ===\n");

  pid_low = fork();
  if (pid_low < 0) {
    printf("priotest: fork failed\n");
    exit(1);
  }
  if (pid_low == 0) {
    setpriority(0, 5);
    printf("  [Low  | prio=%d | pid=%d] STARTED at tick %d\n",
           getpriority(0), getpid(), uptime());
    busy_work(5);
    printf("  [Low  | prio=%d | pid=%d] FINISHED at tick %d\n",
           getpriority(0), getpid(), uptime());
    exit(0);
  }
  setpriority(pid_low, 5);

  pid_high = fork();
  if (pid_high < 0) {
    printf("priotest: fork failed\n");
    exit(1);
  }
  if (pid_high == 0) {
    setpriority(0, 30);
    // Sleep so Low starts running first, then wake up and preempt Low.
    pause(4);
    printf("  [High | prio=%d | pid=%d] WOKE UP & STARTED at tick %d\n",
           getpriority(0), getpid(), uptime());
    busy_work(2);
    printf("  [High | prio=%d | pid=%d] FINISHED at tick %d\n",
           getpriority(0), getpid(), uptime());
    exit(0);
  }
  setpriority(pid_high, 30);

  wait(0);
  wait(0);
}

int
main(int argc, char *argv[])
{
  (void)argc;
  (void)argv;

  printf("Priority Scheduler Test (parent pid=%d, default prio=%d)\n",
         getpid(), getpriority(0));

  // Verify syscall validation
  if (setpriority(0, -1) != -1 || setpriority(0, 101) != -1) {
    printf("priotest: ERROR invalid priority was accepted!\n");
    exit(1);
  }

  // Keep parent at high priority so setup finishes cleanly before children run
  if (setpriority(0, 50) < 0 || getpriority(0) != 50) {
    printf("priotest: ERROR setpriority/getpriority failed!\n");
    exit(1);
  }

  test_priority_order();
  test_preemption();

  printf("\nPriority scheduler test completed at tick %d\n", uptime());
  exit(0);
}
