# 02 — Pthreads Fundamentals & Parallel Algorithms

Covers POSIX thread creation/joining, thread-safe argument passing, mutex protection vs. lock-free reduction, parallel matrix-exponentiation Fibonacci, and parallel merge sort.

## Programs

| File | Description | Usage |
|---|---|---|
| `thread_args_and_join.c` | Passes per-thread IDs safely without loop-variable data races and joins all threads. | `./build/02-pthreads-fundamentals/thread_args_and_join 8` |
| `thread_messages.c` | Spawns 8 worker threads printing localized messages via distinct index storage. | `./build/02-pthreads-fundamentals/thread_messages` |
| `counter_mutex_vs_race.c` | Shared counter incremented concurrently by 2 threads protected by `pthread_mutex_t`. | `./build/02-pthreads-fundamentals/counter_mutex_vs_race 100000` |
| `parallel_sum_array_vs_mutex.c` | Benchmarks lock-free thread-local sum array reduction vs. mutex-locked shared variable accumulation for $\sum_{i=1}^N i$. | `./build/02-pthreads-fundamentals/parallel_sum_array_vs_mutex 1000000 4` |
| `parallel_array_stats.c` | Uses 3 concurrent worker threads to compute average, minimum, and maximum over an input integer file. | `./build/02-pthreads-fundamentals/parallel_array_stats 02-pthreads-fundamentals/sample_numbers.txt` |
| `parallel_fibonacci_matrix.c` | Computes $N$ Fibonacci numbers ($\bmod 10^9+7$) across $1 \dots T$ threads by jumping to each chunk start in $O(\log n)$ via $2 \times 2$ matrix exponentiation. | `./build/02-pthreads-fundamentals/parallel_fibonacci_matrix 40 4` |
| `parallel_merge_sort.c` | Splits input integers across $T$ worker threads (`qsort` per chunk), merges sorted partitions, and writes `sorted.txt`. | `./build/02-pthreads-fundamentals/parallel_merge_sort 02-pthreads-fundamentals/sample_numbers.txt 4` |
