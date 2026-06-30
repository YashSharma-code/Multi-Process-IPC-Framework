#include <sys/ipc.h>
#include <sys/shm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "common.h"

shm_space_t *shm = NULL;
char username[MAX_NAME];

void register_client() {
    pthread_mutex_lock(&shm->mutex);
    
    int assigned_slot = -1;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!shm->registry[i].is_active) {
            assigned_slot = i;
            break;
        }
    }

    if (assigned_slot == -1) {
        fprintf(stderr, "Registration Failure: Maximum active cluster capacity saturated.\n");
        pthread_mutex_unlock(&shm->mutex);
        shmdt(shm);
        exit(1);
    }

    shm->registry[assigned_slot].pid = getpid();
    strncpy(shm->registry[assigned_slot].name, username, MAX_NAME - 1);
    shm->registry[assigned_slot].is_active = true;
    shm->active_client_count++;

    printf("[System]: Successfully registered in slot %d (Active Pool: %d)\n", 
           assigned_slot, shm->active_client_count);
           
    pthread_mutex_unlock(&shm->mutex);
}

void unregister_client() {
    if (!shm) return;
    pthread_mutex_lock(&shm->mutex);
    
    pid_t my_pid = getpid();
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (shm->registry[i].is_active && shm->registry[i].pid == my_pid) {
            shm->registry[i].is_active = false;
            shm->active_client_count--;
            printf("\n[System]: Clean resource unregistration processed.\n");
            break;
        }
    }
    
    pthread_mutex_unlock(&shm->mutex);
}

int main() {
    int shmid = shmget(SHMKEY, SHMSIZE, 0666);
    if (shmid < 0) {
        fprintf(stderr, "Initialization Error: Active server pipeline missing.\n");
        exit(1);
    }

    shm = (shm_space_t*)shmat(shmid, NULL, 0);
    if (shm == (void*)-1) { perror("shmat allocation aborted"); exit(1); }

    printf("Enter custom username: ");
    fgets(username, MAX_NAME, stdin);
    username[strcspn(username, "\n")] = '\0';

    register_client();

    char line[MAX_TEXT];
    while (1) {
        printf("%s> ", username);
        if (!fgets(line, MAX_TEXT, stdin)) break;
        line[strcspn(line, "\n")] = '\0';

        // 1. Wait efficiently until an empty circular buffer slot is available
        sem_wait(&shm->sem_empty);

        // 2. Secure structural write block boundary via Robust Mutex
        int rc = pthread_mutex_lock(&shm->mutex);
        if (rc == EOWNERDEAD) {
            pthread_mutex_consistent(&shm->mutex);
        }

        // 3. Enqueue data packet payload into the queue (tail processing)
        message_t *packet = &shm->queue[shm->tail];
        strncpy(packet->name, username, MAX_NAME - 1);
        strncpy(packet->text, line, MAX_TEXT - 1);
        packet->client_pid = getpid();

        // Increment the queue's write tail pointer using modular arithmetic wrapping
        shm->tail = (shm->tail + 1) % QUEUE_CAPACITY;

        // 4. Release access boundaries
        pthread_mutex_unlock(&shm->mutex);

        // 5. Signal the consumer thread that a fresh message packet is ready
        sem_post(&shm->sem_full);

        if (strcmp(line, "exit") == 0)
            break;
    }

    unregister_client();
    shmdt(shm);
    return 0;
}