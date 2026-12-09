# Operating Systems & Concurrency Lab (CS330)

A systems programming repository in C exploring POSIX process management, virtual memory, multithreading, software and hardware synchronization primitives, classical concurrency problems, and file I/O performance benchmarking.

---

## Repository Structure

| Module | Topic | Key Primitives & Concepts | Directory |
|---|---|---|---|
| **01** | Processes, Virtual Memory & Pipe IPC | `fork()`, `wait()`, `execvp()`, `pipe()`, `open()`/`read()`/`write()`, address space segments | [01-processes-and-memory/](01-processes-and-memory/) |
| **02** | Pthreads & Parallel Algorithms | `pthread_create`/`join`, mutex vs. array reduction, $O(\log n)$ matrix-exp Fibonacci, parallel merge sort | [02-pthreads-fundamentals/](02-pthreads-fundamentals/) |
| **03** | Software Mutual Exclusion | Peterson's 2-thread algorithm, `volatile`, `__sync_synchronize()` memory barriers | [03-software-locks-peterson/](03-software-locks-peterson/) |
| **04** | Producer–Consumer Synchronization | Busy-wait mutexes, C11 atomic CAS bounded-wait fairness, multi-CV blocking queues | [04-producer-consumer-cv-and-busywait/](04-producer-consumer-cv-and-busywait/) |
| **05** | Semaphores & Multi-Stage Pipelines | Counting semaphores (`include/portable_sem.h`), 3-stage pipeline, concurrent file streaming | [05-semaphores-and-pipelines/](05-semaphores-and-pipelines/) |
| **06** | Dining Philosophers | Deadlock-free Tanenbaum state machine (`THINKING` / `HUNGRY` / `EATING`) with semaphores | [06-dining-philosophers/](06-dining-philosophers/) |
| **07** | File I/O & Access-Pattern Benchmarks | Text vs. binary (`fwrite`/`fread`) matrix I/O, parallel binary matrix multiply, hybrid fork+pthread row sums, random vs. sequential read latency | [07-file-io-and-benchmarks/](07-file-io-and-benchmarks/) |
| **08** | xv6 Kernel Custom System Calls | Kernel syscalls (`sys_year`, `sys_getppid`, `sys_getmem`, `sys_getchildmem`), `ptable.lock` traversal | [08-xv6-kernel-syscalls/](08-xv6-kernel-syscalls/) |

> **Portability Note:** [include/portable_sem.h](include/portable_sem.h) uses native POSIX `<semaphore.h>` on Linux/BSD and provides a `pthread_mutex_t` + `pthread_cond_t` counting semaphore fallback on macOS (where unnamed `sem_init()` is deprecated).

---

## Build & Clean

Requires a C11 compiler (`gcc` or `clang`), `make`, and POSIX Threads (`-pthread`). All targets compile cleanly under `-Wall -Wextra -Werror`.

```bash
# Build all 26 host executables into build/
make

# Remove build artifacts and generated runtime files
make clean
```

---

## Quick Start Examples

```bash
# 1. Pipe-based multi-process line summation (writes per-PID output files)
./build/01-processes-and-memory/multiprocess_line_sum 3 01-processes-and-memory/sample_matrix.txt 6

# 2. Lock-free array reduction vs. mutex-locked accumulation (N = 1,000,000, 4 threads)
./build/02-pthreads-fundamentals/parallel_sum_array_vs_mutex 1000000 4

# 3. Parallel merge sort with 4 threads (writes sorted.txt)
./build/02-pthreads-fundamentals/parallel_merge_sort 02-pthreads-fundamentals/sample_numbers.txt 4

# 4. Peterson's software lock with memory barrier (100,000 increments/thread)
./build/03-software-locks-peterson/counter_peterson_lock 100000

# 5. Fair bounded-wait consumer scheduling (buffer=10, items=200, 4 consumers)
./build/04-producer-consumer-cv-and-busywait/fair_bounded_wait_consumers 10 200 4

# 6. 3-stage Producer -> Transformer -> Consumer pipeline (500 items)
./build/05-semaphores-and-pipelines/pipeline_prod_trans_cons 500 16 16 2 2 2

# 7. Deadlock-free Dining Philosophers
./build/06-dining-philosophers/dining_philosophers_sem 06-dining-philosophers/sample_input.txt

# 8. Binary matrix multiplication & random vs. sequential read benchmark
./build/07-file-io-and-benchmarks/matrix_text_and_binary_io 200 200 200 11 12 10 20
./build/07-file-io-and-benchmarks/random_vs_sequential_reads 42 40000
./build/07-file-io-and-benchmarks/parallel_matrix_binary_io 64 64 64 11 12 1 10 4
./build/07-file-io-and-benchmarks/hybrid_fork_pthread_rowsum 12 12 7 1 10 3 4
```

---

## Measured Observations (Apple Silicon ARM64, `-O2`)

| Experiment | Comparison / Workload | Measured Result |
|---|---|---|
| **Parallel Sum (`N = 10^6`, 4 threads)** | Thread-local array reduction vs. per-iteration `pthread_mutex_lock` | `100 µs` vs. `25,112 µs` (**~251× faster** without lock contention) |
| **1P–1C Circular Buffer (`10,000` items, buf=16)** | Unsynchronized vs. Mutex vs. Peterson's Lock | Unsynchronized lost items (`9,945` written) & deadlocked; Mutex `7,643 µs` (`10,000` items); Peterson `1,894 µs` (`10,000` items) |
| **Binary File Access (`40,000` `long long` reads)** | Random `fseek` + `fread` vs. Sequential `fread` on `matmulb` | `30,050 µs` (random) vs. `573 µs` (sequential) (**~52× faster** sequential streaming) |
