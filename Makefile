CC      := cc
CFLAGS  := -std=c11 -Wall -Wextra -Werror -O2 -pthread -Iinclude
LDFLAGS := -pthread

BUILD_DIR := build

SRCS := \
	01-processes-and-memory/fork_children.c \
	01-processes-and-memory/fork_tree.c \
	01-processes-and-memory/exec_wc.c \
	01-processes-and-memory/virtual_address_layout.c \
	01-processes-and-memory/multiprocess_line_sum.c \
	02-pthreads-fundamentals/thread_args_and_join.c \
	02-pthreads-fundamentals/thread_messages.c \
	02-pthreads-fundamentals/counter_mutex_vs_race.c \
	02-pthreads-fundamentals/parallel_sum_array_vs_mutex.c \
	02-pthreads-fundamentals/parallel_array_stats.c \
	02-pthreads-fundamentals/parallel_fibonacci_matrix.c \
	02-pthreads-fundamentals/parallel_merge_sort.c \
	03-software-locks-peterson/counter_peterson_lock.c \
	03-software-locks-peterson/prod_cons_sync_comparison.c \
	04-producer-consumer-cv-and-busywait/spsc_mpmc_busywait_mutex.c \
	04-producer-consumer-cv-and-busywait/mpmc_busywait_mutex.c \
	04-producer-consumer-cv-and-busywait/fair_bounded_wait_consumers.c \
	04-producer-consumer-cv-and-busywait/mpmc_condition_variables.c \
	05-semaphores-and-pipelines/mpmc_semaphores.c \
	05-semaphores-and-pipelines/pipeline_prod_trans_cons.c \
	05-semaphores-and-pipelines/concurrent_file_writer_reader.c \
	06-dining-philosophers/dining_philosophers_sem.c \
	07-file-io-and-benchmarks/matrix_text_and_binary_io.c \
	07-file-io-and-benchmarks/random_vs_sequential_reads.c \
	07-file-io-and-benchmarks/parallel_matrix_binary_io.c \
	07-file-io-and-benchmarks/hybrid_fork_pthread_rowsum.c

BINS := $(patsubst %.c,$(BUILD_DIR)/%,$(SRCS))

.PHONY: all clean

all: $(BINS)

$(BUILD_DIR)/%: %.c include/portable_sem.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

clean:
	rm -rf $(BUILD_DIR)
	rm -f output* sorted.txt abc.txt pipeline_output.txt mat1 mat2 matmul matmulb A.mat B.mat C.mat rowsums
