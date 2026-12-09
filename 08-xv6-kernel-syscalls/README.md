# 08 — xv6 Kernel Custom System Calls

Implements four custom system calls inside the **xv6** teaching OS kernel (tested inside QEMU) along with user-space driver programs.

> **Note:** These files depend on xv6 kernel/user headers (`types.h`, `stat.h`, `user.h`, `defs.h`, `proc.h`) and are designed to be built inside an xv6 source tree rather than directly by the host compiler.

## Implemented System Calls

| Syscall | Number | Kernel Implementation (`kernel_syscalls.c`) | Description |
|---|---|---|---|
| `year()` | `22` | `sys_year()` via `cmostime(&r)` | Returns the current RTC calendar year from CMOS hardware. |
| `getppid()` | `23` | `sys_getppid()` via `myproc()->parent->pid` | Returns the parent process ID of the calling process. |
| `getmem()` | `24` | `sys_getmem()` via `myproc()->sz` | Returns the current process virtual memory size in bytes. |
| `getchildmem()` | `25` | `sys_getchildmem()` -> `getchildsize()` | Acquires `ptable.lock` and sums `p->sz` across all child processes of `myproc()`. |

## Kernel Integration Checklist (xv6)
1. **`syscall.h`**: Add `#define SYS_year 22`, `SYS_getppid 23`, `SYS_getmem 24`, `SYS_getchildmem 25`.
2. **`syscall.c`**: Declare `extern int sys_<name>(void);` and register entries in `syscalls[]`.
3. **`usys.S`**: Add `SYSCALL(year)`, `SYSCALL(getppid)`, `SYSCALL(getmem)`, `SYSCALL(getchildmem)`.
4. **`user.h`**: Add user-space prototypes for all 4 syscalls.
5. **`sysproc.c` & `proc.c`**: Add the implementations from `kernel_syscalls.c`.
6. **`Makefile`**: Add `_getyear`, `_getppid`, and `_lab2` to `UPROGS` and `EXTRA`.
