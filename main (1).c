#include <stdio.h>
#include <stdlib.h>

// easy_threads_pc.c
// Build:  gcc -O2 -pthread -o easy_threads_pc easy_threads_pc.c
// Run:    ./easy_threads_pc

#include <stdio.h>
#include <pthread.h>

#define COUNT 5  // how many numbers to produce/consume

// Shared data (one-slot "mailbox")
int shared_number = 0;      // the number in the mailbox
int has_number    = 0;      // 0 = empty, 1 = has a number

// Synchronization
pthread_mutex_t lock         = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  can_write    = PTHREAD_COND_INITIALIZER; // producer waits while mailbox is full
pthread_cond_t  can_read     = PTHREAD_COND_INITIALIZER; // consumer waits while mailbox is empty

void* producer_thread(void* _) {
    for (int i = 1; i <= COUNT; i++) {
        // Say what we are producing
        printf("Producer: %d\n", i);

        // Put the number in the mailbox
        pthread_mutex_lock(&lock);
        while (has_number)                 // wait until mailbox is empty
            pthread_cond_wait(&can_write, &lock);

        shared_number = i;
        has_number    = 1;
        pthread_cond_signal(&can_read);    // tell consumer there's a number
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void* consumer_thread(void* _) {
    for (int k = 1; k <= COUNT; k++) {
        // Wait for a number to show up
        pthread_mutex_lock(&lock);
        while (!has_number)                // wait until mailbox has a number
            pthread_cond_wait(&can_read, &lock);

        int value = shared_number;         // take the number
        has_number = 0;
        pthread_cond_signal(&can_write);   // tell producer mailbox is empty
        pthread_mutex_unlock(&lock);

        // Print what we consumed
        printf("Consumer: %d\n", value);
    }
    return NULL;
}

int main(void) {
    // Print each line immediately (no buffering), so the order is clear
    setvbuf(stdout, NULL, _IONBF, 0);

    pthread_t prod, cons;
    pthread_create(&prod, NULL, producer_thread, NULL);
    pthread_create(&cons, NULL, consumer_thread, NULL);

    pthread_join(prod, NULL);
    pthread_join(cons, NULL);
    return 0;
}
