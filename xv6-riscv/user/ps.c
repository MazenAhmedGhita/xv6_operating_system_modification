#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

static struct procinfo table[NPROC];

// Same order as enum procstate in kernel/proc.h.
static char *states[] = {
  "unused", "used", "sleeping", "runnable", "running", "zombie"
};

// Check that getptable rejects bad arguments.
static void
test(void)
{
  int bad_count = getptable(0, table);
  int bad_buffer = getptable(NPROC, (struct procinfo*)-1);

  printf("nproc = 0:      %s\n", bad_count == 0 ? "OK" : "FAIL");
  printf("invalid buffer: %s\n", bad_buffer == 0 ? "OK" : "FAIL");
}

int
main(int argc, char *argv[])
{
  int i;

  if(argc == 2 && strcmp(argv[1], "?") == 0){
    printf("Usage: ps        list processes\n");
    printf("       ps test   test invalid arguments\n");
    printf("       ps ?      show this help\n");
    exit(0);
  }
  if(argc == 2 && strcmp(argv[1], "test") == 0){
    test();
    exit(0);
  }
  if(argc != 1){
    fprintf(2, "ps: invalid arguments, try: ps ?\n");
    exit(1);
  }

  if(getptable(NPROC, table) != 1){
    fprintf(2, "ps: getptable failed\n");
    exit(1);
  }

  printf("PID\tPPID\tSTATE\t\tSIZE\tNAME\n");
  // An entry with state 0 (unused) marks the end of the list.
  for(i = 0; i < NPROC && table[i].state != 0; i++){
    printf("%d\t%d\t%s\t%s%d\t%s\n",
           table[i].pid, table[i].ppid, states[table[i].state],
           strlen(states[table[i].state]) < 8 ? "\t" : "",
           (int)table[i].sz, table[i].name);
  }
  exit(0);
}