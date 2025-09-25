#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <inttypes.h>

// get time in seconds
double now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {
    // how many numbers to send
    uint64_t N = (argc >= 2) ? strtoull(argv[1], NULL, 10) : 20000000ULL;

    int fd[2];
    if (pipe(fd) == -1) { perror("pipe"); return 1; }

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }

    if (pid == 0) {
        // child reads
        close(fd[1]);
        uint64_t count = 0, sum = 0, x = 0;

        while (count < N) {
            ssize_t r = read(fd[0], &x, sizeof(x));
            if (r != (ssize_t)sizeof(x)) { perror("read"); _exit(1); }
            sum += x;
            count++;
        }
        close(fd[0]);

        // check result
        uint64_t expect = (N * (N - 1)) / 2;
        if (sum != expect) fprintf(stderr, "checksum mismatch\n");
        _exit(0);
    }

    // parent writes
    close(fd[0]);
    double t0 = now_s();

    for (uint64_t i = 0; i < N; i++) {
        if (write(fd[1], &i, sizeof(i)) != (ssize_t)sizeof(i)) {
            perror("write");
            close(fd[1]);
            (void)waitpid(pid, NULL, 0);
            return 1;
        }
    }
    close(fd[1]);

    // wait and print stats
    (void)waitpid(pid, NULL, 0);
    double sec = now_s() - t0;

    double items_per_s = (double)N / sec;
    double mib_per_s   = (N * 8.0) / (1024.0 * 1024.0) / sec;

    printf("[proc+pipe] N=%" PRIu64 " time=%.6f s rate=%.3f Mitems/s throughput=%.3f MiB/s\n",
           N, sec, items_per_s / 1e6, mib_per_s);
    return 0;
}
