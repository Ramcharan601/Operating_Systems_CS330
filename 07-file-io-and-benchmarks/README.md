# 07 — File I/O Formats, Parallel Matrix I/O & Benchmarks

Compares human-readable text I/O vs. binary `fwrite`/`fread` I/O, benchmarks random `fseek` reads against sequential `fread` streaming, and implements parallel binary matrix operations using threads and hybrid `fork()` + `pthread` workers.

## Programs

| File | Description | Usage |
|---|---|---|
| `matrix_text_and_binary_io.c` | Generates `mat1` ($R \times C$) and `mat2` ($C \times C_2$), multiplies them, prints `sum1`, `sum2`, `sum3`, and writes both text (`matmul`) and binary (`matmulb`). | `./build/07-file-io-and-benchmarks/matrix_text_and_binary_io 200 200 200 11 12 10 20` |
| `random_vs_sequential_reads.c` | Opens `matmulb` and benchmarks $N$ random `fseek` + `fread` operations vs. $N$ sequential `fread` operations. | `./build/07-file-io-and-benchmarks/random_vs_sequential_reads 42 40000` |
| `parallel_matrix_binary_io.c` | Writes binary matrices `A.mat` and `B.mat`, then spawns $T$ threads that seek to disjoint row blocks, multiply in parallel, and write directly into `C.mat`. | `./build/07-file-io-and-benchmarks/parallel_matrix_binary_io 64 64 64 11 12 1 10 4` |
| `hybrid_fork_pthread_rowsum.c` | Splits an $M \times N$ matrix across $C$ forked processes and $T$ threads per process (using semaphores for row accumulation), writing per-row sums into binary `rowsums`. | `./build/07-file-io-and-benchmarks/hybrid_fork_pthread_rowsum 12 12 7 1 10 3 4` |
