# 05 — Counting Semaphores & Multi-Stage Pipelines

Implements bounded buffers using counting semaphores (`include/portable_sem.h`, backed by native `<semaphore.h>` on Linux and a `pthread` mutex/condvar implementation on macOS), a 3-stage pipeline, and concurrent file-backed streaming.

## Programs

| File | Description | Usage |
|---|---|---|
| `mpmc_semaphores.c` | Multi-producer/multi-consumer bounded buffer using three semaphores (`empty_slots`, `full_slots`, `mutex_sem`). | `./build/05-semaphores-and-pipelines/mpmc_semaphores 8 50 2 3` |
| `pipeline_prod_trans_cons.c` | 3-stage pipeline (`Producers -> buf1 -> Transformers (*10) -> buf2 -> Consumers`) synchronized with dual mutex/condition-variable pairs, writing `pipeline_output.txt`. | `./build/05-semaphores-and-pipelines/pipeline_prod_trans_cons 1000 16 16 2 2 2` |
| `concurrent_file_writer_reader.c` | $w$ writer threads append random integers to `abc.txt` while $r$ reader threads concurrently stream and compute head sum (+ latency), tail sum, and total sum via condition variables. | `./build/05-semaphores-and-pipelines/concurrent_file_writer_reader 2 2 42 100 1000 100 100` |
