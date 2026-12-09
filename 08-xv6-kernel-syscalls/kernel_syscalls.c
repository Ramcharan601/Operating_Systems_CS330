/*
 * xv6 Kernel Additions (sysproc.c & proc.c)
 *
 * Add sys_year, sys_getppid, sys_getmem, sys_getchildmem to sysproc.c,
 * and add getchildsize() to proc.c (with declaration in defs.h).
 */

/* --- In sysproc.c --- */

int
sys_year(void)
{
  struct rtcdate r;
  cmostime(&r);
  return r.year;
}

int
sys_getppid(void)
{
  struct proc *parent = myproc()->parent;
  return parent->pid;
}

int
sys_getmem(void)
{
  return myproc()->sz;
}

int
sys_getchildmem(void)
{
  return getchildsize();
}

/* --- In proc.c --- */

int
getchildsize(void)
{
  struct proc *p;
  struct proc *curproc = myproc();
  int total_sz = 0;

  acquire(&ptable.lock);
  for (p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
    if (p->parent == curproc) {
      total_sz += p->sz;
    }
  }
  release(&ptable.lock);

  return total_sz;
}
