#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include <inttypes.h>

// shared data
uint64_t box_value = 0;     // one number
int      box_full  = 0;     // 0 empty, 1 full
uint64_t N = 20000000ULL;   // how many numbers

// sync tools
pthread_mutex_t lock    = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  can_put = PTHREAD_COND_INITIALIZER; // producer waits if full
pthread_cond_t  can_get = PTHREAD_COND_INITIALIZER; // consumer waits if empty

// timer
double now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

// producer: write 0..N-1
void* producer(void* _) {
    for (uint64_t i = 0; i < N; i++) {
        pthread_mutex_lock(&lock);
        while (box_full) pthread_cond_wait(&can_put, &lock);
        box_value = i;
        box_full  = 1;
        pthread_cond_signal(&can_get);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

// consumer: read and sum
void* consumer(void* _) {
    uint64_t cnt = 0, sum = 0;
    while (cnt < N) {
        pthread_mutex_lock(&lock);
        while (!box_full) pthread_cond_wait(&can_get, &lock);
        uint64_t v = box_value;
        box_full = 0;
        pthread_cond_signal(&can_put);
        pthread_mutex_unlock(&lock);
        sum += v;
        cnt++;
    }
    // check sum(0..N-1) = N*(N-1)/2
    uint64_t expect = (N * (N - 1)) / 2;
    if (sum != expect) fprintf(stderr, "checksum mismatch\n");
    return NULL;
}

int main(int argc, char** argv) {
    if (argc >= 2) {
        N = strtoull(argv[1], NULL, 10);
        if (N == 0) { fprintf(stderr, "N must be > 0\n"); return 1; }
    }

    pthread_t prod, cons;

    double t0 = now_s();
    pthread_create(&cons, NULL, consumer, NULL);
    pthread_create(&prod, NULL, producer, NULL);
    pthread_join(prod, NULL);
    pthread_join(cons, NULL);
    double sec = now_s() - t0;

    double items_per_s = (double)N / sec;
    double mib_per_s   = (N * 8.0) / (1024.0 * 1024.0) / sec;

    printf("[threads] N=%" PRIu64 " time=%.6f s rate=%.3f Mitems/s throughput=%.3f MiB/s\n",
           N, sec, items_per_s / 1e6, mib_per_s);
    return 0;
}


