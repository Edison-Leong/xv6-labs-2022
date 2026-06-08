#include "types.h"
#include "riscv.h"
#include "param.h"
#include "defs.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return wait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;

  argint(0, &n);
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;


  argint(0, &n);
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}


#ifdef LAB_PGTBL
int
sys_pgaccess(void)
{
  // [NEW3.3] lab pgtbl: pgaccess() system call
  struct proc *p = myproc();
  uint64 base;       // starting virtual address
  int len;           // number of pages to check
  uint64 mask_addr;  // user-space address to write the bitmask

  argaddr(0, &base);
  argint(1, &len);
  argaddr(2, &mask_addr);

  if(len > 64)  // mask is a 64-bit unsigned int, cannot exceed 64 pages
    return -1;

  unsigned int mask = 0;

  for(int i = 0; i < len; i++){
    uint64 va = base + i * PGSIZE;
    pte_t *pte = walk(p->pagetable, va, 0);
    if(pte == 0)
      return -1;
    if((*pte & PTE_A)){
      mask |= (1 << i);
      *pte &= ~PTE_A;  // clear the accessed bit
    }
  }

  if(copyout(p->pagetable, mask_addr, (char *)&mask, sizeof(mask)) < 0)
    return -1;

  return 0;
}
#endif

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kill(pid);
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
