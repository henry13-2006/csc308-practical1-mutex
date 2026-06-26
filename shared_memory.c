/*
 * CSC 308 - Practical Session 4: Shared Memory Programming
 * Objective: Implement inter-process communication using shared memory
 *
 * Compile: gcc -o shared_memory shared_memory.c -lpthread
 * Run:     ./shared_memory
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <fcntl.h>

/* ── Shared Memory Structure ── */
#define SHM_SIZE    1024        /* Size of shared memory segment in bytes */
#define SEM_NAME    "/csc308_shm_sem"

typedef struct {
    char    message[256];       /* Message written by one process        */
    int     data[10];           /* Array of integers to share            */
    int     data_count;         /* Number of integers written            */
    int     written;            /* Flag: 1 = data written, 0 = empty     */
} SharedData;

int main() {
    printf("==============================================\n");
    printf("  CSC 308 – Practical Session 4\n");
    printf("  Shared Memory Programming\n");
    printf("==============================================\n\n");

    /* ── Step 1: Create a shared memory segment using shmget() ── */
    key_t key = ftok(".", 'S');   /* Generate a unique IPC key */
    if (key == -1) {
        perror("ftok failed");
        return EXIT_FAILURE;
    }

    int shmid = shmget(key, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid == -1) {
        perror("shmget failed");
        return EXIT_FAILURE;
    }
    printf("[MAIN]   Shared memory segment created. ID: %d\n", shmid);

    /* ── Step 4: Create a named semaphore to synchronise access ── */
    sem_unlink(SEM_NAME);   /* Remove any leftover semaphore */
    sem_t *sem = sem_open(SEM_NAME, O_CREAT, 0666, 0);
    if (sem == SEM_FAILED) {
        perror("sem_open failed");
        shmctl(shmid, IPC_RMID, NULL);
        return EXIT_FAILURE;
    }
    printf("[MAIN]   Semaphore created: %s\n\n", SEM_NAME);

    /* ── Fork: create child process ── */
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        sem_close(sem);
        sem_unlink(SEM_NAME);
        shmctl(shmid, IPC_RMID, NULL);
        return EXIT_FAILURE;
    }

    /* ════════════════════════════════════════════
     * PARENT PROCESS – Writer
     * Writes data into shared memory
     * ════════════════════════════════════════════ */
    if (pid > 0) {

        /* Step 2: Attach shared memory in parent process */
        SharedData *shm_ptr = (SharedData *)shmat(shmid, NULL, 0);
        if (shm_ptr == (void *)-1) {
            perror("shmat failed (parent)");
            return EXIT_FAILURE;
        }

        printf("[PARENT] Attached to shared memory.\n");

        /* Step 3: Write data from parent process */
        printf("[PARENT] Writing data to shared memory...\n");

        strcpy(shm_ptr->message, "Hello from Parent Process! (CSC 308 Shared Memory Demo)");

        shm_ptr->data_count = 10;
        for (int i = 0; i < shm_ptr->data_count; i++) {
            shm_ptr->data[i] = (i + 1) * 10;   /* 10, 20, 30 ... 100 */
        }
        shm_ptr->written = 1;

        printf("[PARENT] Message written : \"%s\"\n", shm_ptr->message);
        printf("[PARENT] Data written    : ");
        for (int i = 0; i < shm_ptr->data_count; i++)
            printf("%d ", shm_ptr->data[i]);
        printf("\n\n");

        /* Signal child that data is ready */
        sem_post(sem);
        printf("[PARENT] Signalled child – data is ready.\n\n");

        /* Wait for child to finish */
        wait(NULL);

        /* Step 5: Detach and remove shared memory */
        shmdt(shm_ptr);
        printf("[PARENT] Detached from shared memory.\n");

        shmctl(shmid, IPC_RMID, NULL);
        printf("[PARENT] Shared memory segment removed. (shmctl IPC_RMID)\n");

        sem_close(sem);
        sem_unlink(SEM_NAME);
        printf("[PARENT] Semaphore cleaned up.\n");

    /* ════════════════════════════════════════════
     * CHILD PROCESS – Reader
     * Reads data from shared memory
     * ════════════════════════════════════════════ */
    } else {

        /* Step 2: Attach shared memory in child process */
        SharedData *shm_ptr = (SharedData *)shmat(shmid, NULL, 0);
        if (shm_ptr == (void *)-1) {
            perror("shmat failed (child)");
            exit(EXIT_FAILURE);
        }

        printf("[CHILD]  Attached to shared memory.\n");
        printf("[CHILD]  Waiting for parent to write data...\n\n");

        /* Step 4: Wait on semaphore before reading */
        sem_wait(sem);

        /* Step 3: Read data written by parent */
        printf("[CHILD]  Data received from parent!\n");
        printf("[CHILD]  Message read    : \"%s\"\n", shm_ptr->message);
        printf("[CHILD]  Data read       : ");
        for (int i = 0; i < shm_ptr->data_count; i++)
            printf("%d ", shm_ptr->data[i]);
        printf("\n\n");

        /* Calculate sum as proof of successful read */
        int sum = 0;
        for (int i = 0; i < shm_ptr->data_count; i++)
            sum += shm_ptr->data[i];
        printf("[CHILD]  Sum of received data: %d\n\n", sum);

        /* Step 5: Detach from shared memory */
        shmdt(shm_ptr);
        printf("[CHILD]  Detached from shared memory.\n");

        sem_close(sem);

        exit(EXIT_SUCCESS);
    }

    /* ── Summary (printed by parent after everything) ── */
    printf("\n==============================================\n");
    printf("SUMMARY\n");
    printf("==============================================\n");
    printf("IPC Method   : Shared Memory (System V)\n");
    printf("Sync Method  : POSIX Named Semaphore\n");
    printf("Applications : Database servers, Web servers,\n");
    printf("               Scientific computing, Real-time systems\n");
    printf("\nKey Functions used:\n");
    printf("  shmget()        – create shared memory segment\n");
    printf("  shmat()         – attach memory to process\n");
    printf("  shmdt()         – detach memory from process\n");
    printf("  shmctl(IPC_RMID)– remove shared memory segment\n");
    printf("  sem_open()      – create/open named semaphore\n");
    printf("  sem_wait()      – wait (decrement semaphore)\n");
    printf("  sem_post()      – signal (increment semaphore)\n");
    printf("  sem_unlink()    – remove named semaphore\n");
    printf("\nNote: Shared memory + semaphores = the foundation\n");
    printf("      of high-performance IPC in Linux.\n");
    printf("==============================================\n");

    return EXIT_SUCCESS;
}
