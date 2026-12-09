# 01 — Processes, Virtual Memory & Pipe IPC

Demonstrates POSIX process management (`fork`, `wait`, `execvp`), virtual address space layout, and inter-process communication using anonymous pipes (`pipe`, `read`, `write`).

## Programs

| File | Description | Usage |
|---|---|---|
| `fork_children.c` | Forks 3 child processes, shows isolated copy-on-write globals, and waits for completion. | `./build/01-processes-and-memory/fork_children` |
| `fork_tree.c` | Multi-level `fork()` process tree with parent waiting on direct children. | `./build/01-processes-and-memory/fork_tree` |
| `exec_wc.c` | Replaces a child process image using `execvp("wc", ...)` to count words/lines. | `./build/01-processes-and-memory/exec_wc 01-processes-and-memory/fork_tree.c` |
| `virtual_address_layout.c` | Prints virtual addresses of code (text), initialized data, heap, and stack segments. | `./build/01-processes-and-memory/virtual_address_layout` |
| `multiprocess_line_sum.c` | Parent distributes lines from `sample_matrix.txt` across child processes via `pipe()`, and each child writes per-line and partial sums to a file named after its PID. | `./build/01-processes-and-memory/multiprocess_line_sum 3 01-processes-and-memory/sample_matrix.txt 6` |
