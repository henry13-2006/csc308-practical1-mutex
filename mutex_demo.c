/*
 * CSC 308 - Practical Session 1: Mutex Lock Demonstration
 * Objective: Demonstrate mutual exclusion using pthread mutex locks
 *
 * Compile: gcc -o mutex_demo mutex_demo.c -lpthread
 * Run:     ./mutex_demo
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 5
#define INCREMENT_COUNT 100000

/* ── Shared counter (accessed by all threads) ── */
long counter_with_mutex    = 0;
long counter_without_mutex = 0;

/* ── Mutex variable ── */
pthread_mutex_t mutex;

/* ────────────────────────────────────────────────
 * Thread function: increments counter WITH mutex
 * ──────────────────────────────────────────────── */
void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        pthread_mutex_lock(&mutex);      /* Lock before accessing shared data */
        counter_with_mutex++;
        pthread_mutex_unlock(&mutex);    /* Unlock after done */
    }
    return NULL;
}

/* ────────────────────────────────────────────────
 * Thread function: increments counter WITHOUT mutex
 * (intentionally unsafe to show race condition)
 * ──────────────────────────────────────────────── */
void *increment_without_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        counter_without_mutex++;         /* No protection – race condition! */
    }
    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];

    long expected = (long)NUM_THREADS * INCREMENT_COUNT;

    printf("==============================================\n");
    printf("  CSC 308 – Practical Session 1\n");
    printf("  Mutex Lock Demonstration\n");
    printf("==============================================\n\n");
    printf("Threads     : %d\n", NUM_THREADS);
    printf("Increments  : %d per thread\n", INCREMENT_COUNT);
    printf("Expected    : %ld\n\n", expected);

    /* ── Step 1: Initialize the mutex ── */
    if (pthread_mutex_init(&mutex, NULL) != 0) {
        fprintf(stderr, "ERROR: Mutex initialization failed\n");
        return EXIT_FAILURE;
    }

    /* ══════════════════════════════════════════
     * TEST A: WITH Mutex
     * ══════════════════════════════════════════ */
    printf("--- Running WITH mutex ---\n");

    for (int i = 0; i < NUM_THREADS; i++) {
        if (pthread_create(&threads[i], NULL, increment_with_mutex, NULL) != 0) {
            fprintf(stderr, "ERROR: Could not create thread %d\n", i);
            return EXIT_FAILURE;
        }
    }

    /* Wait for all threads to finish */
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Final counter (WITH mutex)    : %ld\n", counter_with_mutex);
    printf("Result: %s\n\n",
           counter_with_mutex == expected ? "CORRECT ✓" : "WRONG ✗");

    /* ══════════════════════════════════════════
     * TEST B: WITHOUT Mutex
     * ══════════════════════════════════════════ */
    printf("--- Running WITHOUT mutex ---\n");

    for (int i = 0; i < NUM_THREADS; i++) {
        if (pthread_create(&threads[i], NULL, increment_without_mutex, NULL) != 0) {
            fprintf(stderr, "ERROR: Could not create thread %d\n", i);
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Final counter (WITHOUT mutex) : %ld\n", counter_without_mutex);
    printf("Result: %s\n\n",
           counter_without_mutex == expected ? "Happened to be correct (lucky run)" : "INCORRECT ✗ (race condition!)");

    /* ── Step 5: Destroy the mutex ── */
    pthread_mutex_destroy(&mutex);

    /* ── Summary ── */
    printf("==============================================\n");
    printf("SUMMARY\n");
    printf("==============================================\n");
    printf("Expected value        : %ld\n", expected);
    printf("With    mutex result  : %ld  (%s)\n",
           counter_with_mutex,
           counter_with_mutex == expected ? "CORRECT" : "WRONG");
    printf("Without mutex result  : %ld  (%s)\n",
           counter_without_mutex,
           counter_without_mutex == expected ? "Correct (lucky)" : "INCORRECT – race condition");
    printf("\nKey Functions used:\n");
    printf("  pthread_mutex_init()    – initialise mutex\n");
    printf("  pthread_mutex_lock()    – acquire lock\n");
    printf("  pthread_mutex_unlock()  – release lock\n");
    printf("  pthread_mutex_destroy() – clean up mutex\n");
    printf("==============================================\n");

    return EXIT_SUCCESS;
}
