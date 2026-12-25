#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"
#include "datetime.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_getppid(void)
{
  return kgetppid();
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// Seconds since 1 Jan 1970 (UTC) when the system booted.
// The Makefile passes the build time; this is only a fallback.
#ifndef BOOT_EPOCH
#define BOOT_EPOCH 1798156800UL   // 25 Dec 2026 00:00:00 UTC
#endif

// The time CSR counts at 10 MHz on QEMU's virt machine.
#define TIMER_HZ 10000000UL

static int
isleap(int y)
{
  return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

// Convert seconds since 1970 into a calendar date and time.
static void
epoch_to_datetime(uint64 t, struct datetime *dt)
{
  static int mdays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  uint64 days = t / 86400;
  int secs = t % 86400;
  int year = 1970;
  int month = 0;
  int len;

  dt->hour = secs / 3600;
  dt->minute = (secs % 3600) / 60;
  dt->second = secs % 60;

  // Subtract whole years, then whole months.
  while(days >= (len = isleap(year) ? 366 : 365)){
    days -= len;
    year++;
  }
  while(days >= (len = mdays[month] + (month == 1 && isleap(year)))){
    days -= len;
    month++;
  }

  dt->year = year;
  dt->month = month + 1;
  dt->day = days + 1;
}

uint64
sys_datetime(void)
{
  uint64 addr;
  struct datetime dt;

  argaddr(0, &addr);
  epoch_to_datetime(BOOT_EPOCH + r_time() / TIMER_HZ, &dt);
  if(either_copyout(1, addr, &dt, sizeof(dt)) < 0)
    return -1;
  return 0;
}

uint64
sys_setpriority(void)
{
  int pid, priority;

  argint(0, &pid);
  argint(1, &priority);
  return ksetpriority(pid, priority);
}

uint64
sys_getpriority(void)
{
  int pid;

  argint(0, &pid);
  return kgetpriority(pid);
}
