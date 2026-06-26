/*
 * CSC 308 - Practical Session 3: Semaphore Implementation in C
 * Objective: Compare mutex locks and semaphores for protecting shared resources
 *
 * Compile: gcc -o semaphore_demo semaphore_demo.c -lpthread
 * Run:     ./semaphore_demo
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define NUM_THREADS        9    /* Total threads to create per test  */
#define MAX_CONCURRENT     3    /* Max threads allowed at once (counting semaphore) */
#define INCREMENT_COUNT    100000

/* ── Shared counter ── */
long counter_mutex     = 0;
long counter_semaphore = 0;

/* ── Synchronisation primitives ── */
pthread_mutex_t mutex;          /* Binary mutex lock                  */
sem_t binary_sem;               /* Binary semaphore (acts like mutex) */
sem_t counting_sem;             /* Counting semaphore (allows N at once) */

/* Track how many threads are inside the critical section at once */
int active_threads = 0;
int max_seen       = 0;         /* Peak concurrency observed           */
pthread_mutex_t track_mutex;    /* Protects active_threads & max_seen  */

/* ────────────────────────────────────────────────
 * Thread function: protect counter WITH mutex
 * ──────────────────────────────────────────────── */
void *mutex_thread(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        pthread_mutex_lock(&mutex);
        counter_mutex++;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

/* ────────────────────────────────────────────────
 * Thread function: protect counter with BINARY semaphore
 * ──────────────────────────────────────────────── */
void *binary_sem_thread(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        sem_wait(&binary_sem);
        counter_semaphore++;
        sem_post(&binary_sem);
    }
    return NULL;
}

/* ────────────────────────────────────────────────
 * Thread function: counting semaphore demo
 * Allows up to MAX_CONCURRENT threads simultaneously
 * ──────────────────────────────────────────────── */
void *counting_sem_thread(void *arg) {
    int id = *(int *)arg;

    sem_wait(&counting_sem);   /* Acquire a slot */

    /* Track concurrency */
    pthread_mutex_lock(&track_mutex);
    active_threads++;
    if (active_threads > max_seen) max_seen = active_threads;
    printf("  Thread %2d ENTERED  | Active threads: %d\n", id, active_threads);
    pthread_mutex_unlock(&track_mutex);

    sleep(1);   /* Simulate work inside critical section */

    pthread_mutex_lock(&track_mutex);
    active_threads--;
    printf("  Thread %2d EXITED   | Active threads: %d\n", id, active_threads);
    pthread_mutex_unlock(&track_mutex);

    sem_post(&counting_sem);   /* Release the slot */

    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];
    long expected = (long)NUM_THREADS * INCREMENT_COUNT;

    printf("==============================================\n");
    printf("  CSC 308 – Practical Session 3\n");
    printf("  Semaphore Implementation in C\n");
    printf("==============================================\n\n");

    /* ── Initialise all primitives ── */
    pthread_mutex_init(&mutex,       NULL);
    pthread_mutex_init(&track_mutex, NULL);
    sem_init(&binary_sem,   0, 1);               /* Binary: starts at 1      */
    sem_init(&counting_sem, 0, MAX_CONCURRENT);  /* Counting: starts at N    */

    /* ══════════════════════════════════════════
     * TEST 1: Mutex Lock
     * ══════════════════════════════════════════ */
    printf("--- TEST 1: Mutex Lock ---\n");
    printf("Threads: %d | Increments per thread: %d\n", NUM_THREADS, INCREMENT_COUNT);
    printf("Expected: %ld\n\n", expected);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, mutex_thread, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("Result (mutex)             : %ld  %s\n\n",
           counter_mutex,
           counter_mutex == expected ? "CORRECT ✓" : "WRONG ✗");

    /* ══════════════════════════════════════════
     * TEST 2: Binary Semaphore
     * ══════════════════════════════════════════ */
    printf("--- TEST 2: Binary Semaphore ---\n");
    printf("Threads: %d | Increments per thread: %d\n", NUM_THREADS, INCREMENT_COUNT);
    printf("Expected: %ld\n\n", expected);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, binary_sem_thread, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("Result (binary semaphore)  : %ld  %s\n\n",
           counter_semaphore,
           counter_semaphore == expected ? "CORRECT ✓" : "WRONG ✗");

    /* ══════════════════════════════════════════
     * TEST 3: Counting Semaphore
     * Allows MAX_CONCURRENT threads simultaneously
     * ══════════════════════════════════════════ */
    printf("--- TEST 3: Counting Semaphore (max %d threads at once) ---\n\n",
           MAX_CONCURRENT);

    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i + 1;
        pthread_create(&threads[i], NULL, counting_sem_thread, &thread_ids[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("\nMax concurrent threads observed : %d (limit was %d)  %s\n\n",
           max_seen, MAX_CONCURRENT,
           max_seen <= MAX_CONCURRENT ? "CORRECT ✓" : "EXCEEDED LIMIT ✗");

    /* ── Clean up ── */
    pthread_mutex_destroy(&mutex);
    pthread_mutex_destroy(&track_mutex);
    sem_destroy(&binary_sem);
    sem_destroy(&counting_sem);

    /* ── Summary ── */
    printf("==============================================\n");
    printf("SUMMARY\n");
    printf("==============================================\n");
    printf("Mutex result           : %ld  (%s)\n",
           counter_mutex, counter_mutex == expected ? "CORRECT" : "WRONG");
    printf("Binary semaphore result: %ld  (%s)\n",
           counter_semaphore, counter_semaphore == expected ? "CORRECT" : "WRONG");
    printf("Max concurrency seen   : %d / %d allowed\n", max_seen, MAX_CONCURRENT);
    printf("\nKey Takeaway:\n");
    printf("  Mutexes    -> simple binary exclusion (1 thread at a time)\n");
    printf("  Semaphores -> flexible; counting semaphores allow N threads\n");
    printf("  Use counting semaphores for resource pools\n");
    printf("  (e.g. databases, printers, connection pools)\n");
    printf("\nKey Functions used:\n");
    printf("  sem_init()    – initialise semaphore\n");
    printf("  sem_wait()    – decrement / acquire\n");
    printf("  sem_post()    – increment / release\n");
    printf("  sem_destroy() – clean up semaphore\n");
    printf("==============================================\n");

    return EXIT_SUCCESS;
}
