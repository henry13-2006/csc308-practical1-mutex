/*
 * CSC 308 - Practical Session 2: Producer-Consumer Simulation
 * Objective: Implement the Producer-Consumer problem using POSIX semaphores
 *
 * Compile: gcc -o producer_consumer producer_consumer.c -lpthread
 * Run:     ./producer_consumer
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE  5    /* Fixed size circular buffer */
#define NUM_ITEMS    10   /* Total items to produce/consume */

/* ── Circular Buffer ── */
int buffer[BUFFER_SIZE];
int in  = 0;   /* Producer inserts at this index */
int out = 0;   /* Consumer removes from this index */

/* ── Semaphores ── */
sem_t mutex;         /* Binary semaphore – mutual exclusion (1) */
sem_t empty;         /* Counts empty slots in buffer (N)        */
sem_t full;          /* Counts full slots in buffer (0)         */

/* ────────────────────────────────────────────────
 * Producer Thread
 * Generates items and places them into the buffer
 * ──────────────────────────────────────────────── */
void *producer(void *arg) {
    for (int item = 1; item <= NUM_ITEMS; item++) {

        sleep(1);   /* Simulate time taken to produce an item */

        /* Wait for an empty slot */
        sem_wait(&empty);
        /* Acquire mutex before accessing buffer */
        sem_wait(&mutex);

        /* ── Critical Section: insert item ── */
        buffer[in] = item;
        printf("[PRODUCER] Produced item %2d --> buffer[%d]  | Buffer status: ", item, in);
        in = (in + 1) % BUFFER_SIZE;

        /* Print current buffer contents */
        int idx = out;
        int count = 0;
        int tmp_in = in, tmp_out = out;
        /* Count items in buffer */
        int filled = (tmp_in - tmp_out + BUFFER_SIZE) % BUFFER_SIZE;
        printf("[");
        for (int i = 0; i < BUFFER_SIZE; i++) {
            if (i < filled) printf("%2d ", buffer[(tmp_out + i) % BUFFER_SIZE]);
            else            printf(" _ ");
        }
        printf("]\n");

        /* Release mutex and signal a full slot */
        sem_post(&mutex);
        sem_post(&full);
    }
    return NULL;
}

/* ────────────────────────────────────────────────
 * Consumer Thread
 * Removes items from the buffer and consumes them
 * ──────────────────────────────────────────────── */
void *consumer(void *arg) {
    for (int i = 0; i < NUM_ITEMS; i++) {

        sleep(2);   /* Consumer is slower than producer */

        /* Wait for a full slot */
        sem_wait(&full);
        /* Acquire mutex before accessing buffer */
        sem_wait(&mutex);

        /* ── Critical Section: remove item ── */
        int item = buffer[out];
        printf("[CONSUMER] Consumed item %2d <-- buffer[%d]  | Buffer status: ", item, out);
        out = (out + 1) % BUFFER_SIZE;

        /* Print current buffer contents */
        int tmp_in = in, tmp_out = out;
        int filled = (tmp_in - tmp_out + BUFFER_SIZE) % BUFFER_SIZE;
        printf("[");
        for (int i = 0; i < BUFFER_SIZE; i++) {
            if (i < filled) printf("%2d ", buffer[(tmp_out + i) % BUFFER_SIZE]);
            else            printf(" _ ");
        }
        printf("]\n");

        /* Release mutex and signal an empty slot */
        sem_post(&mutex);
        sem_post(&empty);
    }
    return NULL;
}

int main() {
    pthread_t prod_thread, cons_thread;

    printf("==============================================\n");
    printf("  CSC 308 – Practical Session 2\n");
    printf("  Producer-Consumer Simulation\n");
    printf("==============================================\n");
    printf("Buffer Size : %d slots\n", BUFFER_SIZE);
    printf("Total Items : %d\n\n", NUM_ITEMS);
    printf("  _ = empty slot\n\n");

    /* ── Step 1: Initialize semaphores ── */
    sem_init(&mutex, 0, 1);           /* mutex  starts at 1 (binary)   */
    sem_init(&empty, 0, BUFFER_SIZE); /* empty  starts at N (all empty) */
    sem_init(&full,  0, 0);           /* full   starts at 0 (none full) */

    /* ── Step 2: Create producer and consumer threads ── */
    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    /* ── Step 3: Wait for both threads to finish ── */
    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    /* ── Step 4: Destroy semaphores ── */
    sem_destroy(&mutex);
    sem_destroy(&empty);
    sem_destroy(&full);

    printf("\n==============================================\n");
    printf("SUMMARY\n");
    printf("==============================================\n");
    printf("All %d items produced and consumed successfully!\n", NUM_ITEMS);
    printf("No race conditions, no buffer overflows.\n");
    printf("\nKey Functions used:\n");
    printf("  sem_init()    – initialise semaphore\n");
    printf("  sem_wait()    – decrement (wait/lock)\n");
    printf("  sem_post()    – increment (signal/unlock)\n");
    printf("  sem_destroy() – clean up semaphore\n");
    printf("==============================================\n");

    return EXIT_SUCCESS;
}
