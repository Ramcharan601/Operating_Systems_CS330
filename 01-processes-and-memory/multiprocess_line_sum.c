#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_LINE_LEN 1024

static void write_all(int fd, const void *buf, size_t len) {
    const char *p = (const char *)buf;
    size_t written = 0;
    while (written < len) {
        ssize_t n = write(fd, p + written, len - written);
        if (n <= 0) {
            perror("write");
            exit(EXIT_FAILURE);
        }
        written += (size_t)n;
    }
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <num_children> <file> <num_lines>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int num_children = atoi(argv[1]);
    const char *filepath = argv[2];
    int num_lines = atoi(argv[3]);

    if (num_children <= 0 || num_lines <= 0 || num_lines % num_children != 0) {
        fprintf(stderr, "Error: num_children and num_lines must be positive and num_lines divisible by num_children.\n");
        return EXIT_FAILURE;
    }

    FILE *stream = fopen(filepath, "r");
    if (!stream) {
        perror("fopen");
        return EXIT_FAILURE;
    }

    char **lines = calloc((size_t)num_lines, sizeof(char *));
    if (!lines) {
        perror("calloc");
        fclose(stream);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < num_lines; i++) {
        size_t cap = 0;
        ssize_t nread = getline(&lines[i], &cap, stream);
        if (nread == -1) {
            fprintf(stderr, "Error: file has fewer than %d lines.\n", num_lines);
            for (int k = 0; k < i; k++) free(lines[k]);
            free(lines);
            fclose(stream);
            return EXIT_FAILURE;
        }
    }
    fclose(stream);

    int lines_per_child = num_lines / num_children;
    int (*pipes)[2] = malloc((size_t)num_children * sizeof(int[2]));
    if (!pipes) {
        perror("malloc");
        for (int i = 0; i < num_lines; i++) free(lines[i]);
        free(lines);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < num_children; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe");
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < num_children; i++) {
        pid_t rc = fork();
        if (rc < 0) {
            perror("fork");
            exit(EXIT_FAILURE);
        } else if (rc == 0) {
            /* Child closes unused pipe ends */
            for (int j = 0; j < num_children; j++) {
                close(pipes[j][1]);
                if (j != i) {
                    close(pipes[j][0]);
                }
            }

            char out_name[64];
            snprintf(out_name, sizeof(out_name), "%d", (int)getpid());
            int out_fd = open(out_name, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (out_fd < 0) {
                perror("open");
                exit(EXIT_FAILURE);
            }

            char buf[MAX_LINE_LEN];
            long long partial_global_sum = 0;

            for (int l = 0; l < lines_per_child; l++) {
                size_t len = 0;
                if (read(pipes[i][0], &len, sizeof(len)) != sizeof(len)) {
                    perror("read length");
                    exit(EXIT_FAILURE);
                }
                if (len >= sizeof(buf)) {
                    fprintf(stderr, "Line exceeds buffer size %d\n", MAX_LINE_LEN);
                    exit(EXIT_FAILURE);
                }
                size_t got = 0;
                while (got < len) {
                    ssize_t r = read(pipes[i][0], buf + got, len - got);
                    if (r <= 0) {
                        perror("read line");
                        exit(EXIT_FAILURE);
                    }
                    got += (size_t)r;
                }
                buf[len] = '\0';

                long long line_sum = 0;
                char *saveptr = NULL;
                char *tok = strtok_r(buf, " \t\r\n", &saveptr);
                while (tok) {
                    line_sum += atoll(tok);
                    tok = strtok_r(NULL, " \t\r\n", &saveptr);
                }
                partial_global_sum += line_sum;

                char out_line[64];
                int out_len = snprintf(out_line, sizeof(out_line), "%lld\n", line_sum);
                write_all(out_fd, out_line, (size_t)out_len);
            }

            char total_line[64];
            int total_len = snprintf(total_line, sizeof(total_line), "%lld\n", partial_global_sum);
            write_all(out_fd, total_line, (size_t)total_len);

            close(out_fd);
            close(pipes[i][0]);
            for (int k = 0; k < num_lines; k++) free(lines[k]);
            free(lines);
            free(pipes);
            exit(EXIT_SUCCESS);
        }
    }

    /* Parent distributes lines over pipes and closes write ends */
    for (int i = 0; i < num_children; i++) {
        close(pipes[i][0]);
        for (int l = 0; l < lines_per_child; l++) {
            const char *line = lines[i * lines_per_child + l];
            size_t len = strlen(line);
            write_all(pipes[i][1], &len, sizeof(len));
            write_all(pipes[i][1], line, len);
        }
        close(pipes[i][1]);
    }

    for (int i = 0; i < num_children; i++) {
        wait(NULL);
    }

    for (int i = 0; i < num_lines; i++) free(lines[i]);
    free(lines);
    free(pipes);
    return 0;
}
