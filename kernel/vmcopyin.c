// [NEW3.3] Simplified copyin/copyinstr implementations using per-process kernel page table
// These functions rely on the fact that user pages are already mapped in the kernel
// page table, so we can use kernel virtual addresses directly.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "proc.h"

// [NEW3.3] Copy len bytes from srcva to dst using the kernel page table mapping.
// Since user pages are mapped in the process's kernel page table (without PTE_U),
// the kernel can access them directly via phys-to-virt mapping.
int
copyin_new(pagetable_t pagetable, char *dst, uint64 srcva, uint64 len)
{
  // [NEW3.3] Use the user page table to walk the user address and get its physical address.
  pte_t *pte;
  uint64 pa, i;
  
  for(i = 0; i < len; i += PGSIZE){
    uint64 va = PGROUNDDOWN(srcva + i);
    if(va >= MAXVA)
      return -1;
    pte = walk(pagetable, va, 0);
    if(pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0)
      return -1;
    pa = PTE2PA(*pte);
    uint64 off = (srcva + i) - va;
    uint64 n = PGSIZE - off;
    if(n > len - i)
      n = len - i;
    memmove(dst + i, (void *)(pa + off), n);
  }
  return 0;
}

// [NEW3.3] Copy a null-terminated string from user to kernel using the kernel page table mapping.
int
copyinstr_new(pagetable_t pagetable, char *dst, uint64 srcva, uint64 max)
{
  pte_t *pte;
  uint64 pa, i;
  int got_null = 0;
  
  for(i = 0; i < max && !got_null;){
    uint64 va = PGROUNDDOWN(srcva + i);
    if(va >= MAXVA)
      return -1;
    pte = walk(pagetable, va, 0);
    if(pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0)
      return -1;
    pa = PTE2PA(*pte);
    
    uint64 off = (srcva + i) - va;
    while(off < PGSIZE && i < max && !got_null){
      char c = *(char *)(pa + off);
      dst[i] = c;
      if(c == '\0')
        got_null = 1;
      i++;
      off++;
    }
  }
  
  if(got_null)
    return 0;
  return -1;
}

// [NEW3.3] Copy user page mappings from the user page table to the kernel page table.
// This allows the kernel to access user memory directly when using the process's
// kernel page table. We must remove the PTE_U flag since the kernel cannot access
// user-flagged pages in supervisor mode.
void
u2kvmcopy(pagetable_t pagetable, pagetable_t kernelpt, uint64 oldsz, uint64 newsz)
{
  pte_t *pte_from, *pte_to;
  oldsz = PGROUNDUP(oldsz);
  
  for(uint64 i = oldsz; i < newsz; i += PGSIZE){
    // Get the PTE from the user page table
    if((pte_from = walk(pagetable, i, 0)) == 0)
      panic("u2kvmcopy: src pte does not exist");
    if((*pte_from & PTE_V) == 0)
      panic("u2kvmcopy: page not present");
    
    // Get or create the PTE in the kernel page table
    if((pte_to = walk(kernelpt, i, 1)) == 0)
      panic("u2kvmcopy: pte walk failed");
    
    // Copy the physical address and flags, but remove PTE_U
    // (kernel cannot access user-flagged pages)
    uint64 pa = PTE2PA(*pte_from);
    uint flags = (PTE_FLAGS(*pte_from)) & (~PTE_U);
    *pte_to = PA2PTE(pa) | flags | PTE_V;
  }
}
