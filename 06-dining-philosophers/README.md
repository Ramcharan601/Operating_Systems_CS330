# 06 — Dining Philosophers (Semaphores)

Deadlock-free solution to the Dining Philosophers problem using Tanenbaum's state-machine algorithm (`THINKING`, `HUNGRY`, `EATING`) and per-philosopher private semaphores.

## Design
* A shared binary semaphore `lock` guards transitions in `state[N]`.
* A philosopher transitions to `EATING` only when neither `left(i)` nor `right(i)` is `EATING` (eliminating hold-and-wait / circular deadlock on individual chopsticks).
* Upon finishing a meal, `put_forks(i)` tests both neighbors and wakes them via `sem_post(&s[neighbor])`.

## Usage
```bash
./build/06-dining-philosophers/dining_philosophers_sem 06-dining-philosophers/sample_input.txt
```
