# 04 — Bounded-Buffer Producer–Consumer (Busy-Wait, Bounded-Wait & Condition Variables)

Progresses from spin-based single-producer/multi-consumer locks to fair bounded-wait scheduling and blocking multi-producer/multi-consumer condition variables.

## Programs

| File | Description | Usage |
|---|---|---|
| `spsc_mpmc_busywait_mutex.c` | 1 producer and $t$ consumers sharing a bounded circular buffer using busy waiting + mutex, writing `output_<t>`. | `./build/04-producer-consumer-cv-and-busywait/spsc_mpmc_busywait_mutex 10 1000 4` |
| `mpmc_busywait_mutex.c` | $P$ producers and $C$ consumers with busy waiting + mutex, writing `output_<P+C>`. | `./build/04-producer-consumer-cv-and-busywait/mpmc_busywait_mutex 10 1000 2 4` |
| `fair_bounded_wait_consumers.c` | Enforces bounded-wait fairness among consumer threads using C11 atomic compare-and-swap (`waiting[]` circular handoff) so no consumer starves. | `./build/04-producer-consumer-cv-and-busywait/fair_bounded_wait_consumers 10 100 4` |
| `mpmc_condition_variables.c` | Blocking multi-producer/multi-consumer circular buffer using two condition variables (`cond_full`, `cond_empty`) and cascade broadcasts on termination. | `./build/04-producer-consumer-cv-and-busywait/mpmc_condition_variables 16 10000 4 4` |
