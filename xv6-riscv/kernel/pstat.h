// Process information returned by getptable().
// Shared by the kernel and user programs.
struct procinfo {
  int pid;
  int ppid;
  int state;       // same order as enum procstate in proc.h
  uint64 sz;       // memory size in bytes
  char name[16];
};