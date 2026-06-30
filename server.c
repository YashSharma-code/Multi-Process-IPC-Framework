#include <sys/ipc.h>
#include <sys/shm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include "common.h"

void system_log(const char *level, const char *message) {
    time_t now;
    time(&now);
    char t_buf[26];
    struct tm *tm_info = localtime(&now);
    strftime(t_buf, 26, "%Y-%m-%d %H:%M:%S", tm_info);
    fprintf(stdout, "[%s] [%s] %s\n", t_buf, level, message);
    fflush(stdout);
}

int main() {
    system_log("INFO", "Initializing Shared Memory Master Engine...");

    int shmid = shmget(SHMKEY, SHMSIZE, IPC_CREAT | 0666);
    if (shmid < 0) { perror("shmget failed"); exit(1); }

    shm_space_t *shm = (shm_space_t*)shmat(shmid, NULL, 0);
    if (shm == (void*)-1) { perror("shmat failed"); exit(1); }

    // Clear memory space allocation layout completely
    memset(shm, 0, SHMSIZE);

    // Synchronized Attribute Calibration Protocols
    pthread_mutexattr_t mutex_attr;
    pthread_mutexattr_init(&mutex_attr);
    pthread_mutexattr_setpshared(&mutex_attr, PTHREAD_PROCESS_SHARED);
    pthread_mutexattr_setrobust(&mutex_attr, PTHREAD_MUTEX_ROBUST);
    pthread_mutex_init(&shm->mutex, &mutex_attr);
    pthread_mutexattr_destroy(&mutex_attr);

    // Initialize Semaphores for Concurrent Bounded Queue Flow
    sem_init(&shm->sem_empty, 1, QUEUE_CAPACITY); 
    sem_init(&shm->sem_full, 1, 0);               

    shm->head = 0;
    shm->tail = 0;
    shm->active_client_count = 0;

    system_log("READY", "Kernel primitives calibrated. Consumer queue loop active.");

    char log_msg[512];
    while (1) {
        // Event-driven read hook: sleep efficiently with 0% CPU consumption until sem_full > 0
        sem_wait(&shm->sem_full);

        int rc = pthread_mutex_lock(&shm->mutex);
        if (rc == EOWNERDEAD) {
            pthread_mutex_consistent(&shm->mutex);
            system_log("WARN", "Recovered mutex from a terminated client context.");
        }

        // Dequeue data packet out of the concurrent ring buffer (head processing)
        message_t packet = shm->queue[shm->head];
        shm->head = (shm->head + 1) % QUEUE_CAPACITY;

        pthread_mutex_unlock(&shm->mutex);
        sem_post(&shm->sem_empty); // Instantly notify waiting producers that a slot opened up

        // Print message execution audit log
        snprintf(log_msg, sizeof(log_msg), "Message processed -> PID [%d] [%s]: %s", 
                 packet.client_pid, packet.name, packet.text);
        system_log("CONSUMER_ENG", log_msg);

        if (strcmp(packet.text, "exit") == 0) {
            system_log("INFO", "Exit statement intercepted. Initiating teardown routine.");
            break;
        }
    }

    // Resource Teardown and Memory Reclamation
    sem_destroy(&shm->sem_empty);
    sem_destroy(&shm->sem_full);
    pthread_mutex_destroy(&shm->mutex);
    shmdt(shm);
    shmctl(shmid, IPC_RMID, NULL);
    
    system_log("SUCCESS", "System memory cleaned. Process safely halted.");
    return 0;
}