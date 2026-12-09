# 03 — Software Mutual Exclusion (Peterson's Algorithm)

Explores user-space software synchronization using Peterson's 2-thread algorithm with `volatile` flags and hardware memory barriers (`__sync_synchronize()`).

## Programs

| File | Description | Usage |
|---|---|---|
| `counter_peterson_lock.c` | Fixes a 2-thread counter race condition purely in software using Peterson's algorithm and memory barriers. | `./build/03-software-locks-peterson/counter_peterson_lock 100000` |
| `prod_cons_sync_comparison.c` | Compares 1-producer / 1-consumer circular buffer execution across (A) unsynchronized (race/deadlock-guarded), (B) `pthread_mutex_t`, and (C) Peterson's lock, writing `output_a.txt`, `output_b.txt`, and `output_c.txt`. | `./build/03-software-locks-peterson/prod_cons_sync_comparison 16 10000` |
