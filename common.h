#ifndef COMMON_H
#define COMMON_H

#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>

#define MAX_NAME        32
#define MAX_TEXT       256
#define QUEUE_CAPACITY   8   // Dimension of the concurrent ring buffer queue
#define MAX_CLIENTS     16   // Maximum concurrent active processes tracked
#define SHMKEY      0xBEEF
#define SHMSIZE     sizeof(shm_space_t)

// Data packet capsule
typedef struct {
    char name[MAX_NAME];
    char text[MAX_TEXT];
    pid_t client_pid;
} message_t;

// Client tracking record
typedef struct {
    pid_t pid;
    char name[MAX_NAME];
    bool is_active;
} client_info_t;

// Central Shared Memory Layout
typedef struct {
    // 1. Concurrent Bounded Queue Component
    message_t queue[QUEUE_CAPACITY];
    int head; // Points to the next element to read (Consumer index)
    int tail; // Points to the next slot to fill (Producer index)

    // 2. State-Driven Client Registry
    client_info_t registry[MAX_CLIENTS];
    int active_client_count;

    // 3. Hardware/Kernel Synchronization Primitives
    pthread_mutex_t mutex;    // Protects ring buffer indexes and client registry edits
    sem_t sem_empty;          // Tracks unallocated buffer slots (Producer leverage)
    sem_t sem_full;           // Tracks readable buffer packets (Consumer leverage)
} shm_space_t;

#endif