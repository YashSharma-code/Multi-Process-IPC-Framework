# Multi-Process IPC Framework

A high-performance **Multi-Producer Single-Consumer (MPSC)** Inter-Process Communication framework built in **C** for Linux using **System V Shared Memory**, **POSIX Semaphores**, and **Robust Pthread Mutexes**.

The framework enables multiple independent producer processes to communicate with a single consumer through a shared-memory bounded circular queue while ensuring synchronization, fault tolerance, and crash recovery.

---

## Features

- Multi-Producer Single-Consumer (MPSC) architecture
- System V Shared Memory based communication
- Shared-memory client registration
- Bounded circular queue
- Process-shared POSIX semaphores
- Robust pthread mutexes
- Crash recovery using `EOWNERDEAD`
- Busy-wait free synchronization
- Low-latency message passing
- Linux systems programming

---

## Architecture

```
                 +-----------------------+
                 |      server.c         |
                 |      Consumer         |
                 +-----------▲-----------+
                             │
                        sem_full
                             │
=============================================================
                Shared Memory (System V IPC)
=============================================================

+-----------------------------------------------------------+
|                 Client Registration Table                 |
+-----------------------------------------------------------+

+-----------------------------------------------------------+
|                 Bounded Circular Queue                    |
|                                                           |
|    head -----------------------------> tail               |
+-----------------------------------------------------------+

+-----------------------------------------------------------+
|  Robust Mutex | sem_empty | sem_full | Queue Metadata     |
+-----------------------------------------------------------+

=============================================================
          ▲                         ▲
          │                         │
     Chatroom.c                Chatroom.c
      Producer                  Producer
```

---

## Project Structure

```
.
├── common.h      # Shared data structures, queue layout, client registry and synchronization primitives
├── server.c      # Consumer process that initializes shared memory and processes queued messages
└── Chatroom.c    # Producer process that registers clients and publishes messages
```

---

## Design

### Shared Memory

The framework uses **System V Shared Memory** (`shmget`, `shmat`) to establish a shared communication region accessible by all participating processes.

The shared region stores:

- Client registration table
- Bounded circular message queue
- Queue metadata
- Synchronization primitives

---

### Client Registration

Every producer registers itself in a shared client registry before sending messages.

Each registration stores:

- Process ID
- Username
- Active status

allowing the framework to maintain a consistent view of connected clients.

---

### Circular Queue

A bounded ring buffer enables efficient FIFO message passing.

Each message contains:

- Sender name
- Message text
- Process ID

The queue maintains `head` and `tail` indices for O(1) enqueue and dequeue operations.

---

### Synchronization

The producer-consumer workflow is synchronized using process-shared POSIX semaphores.

Producer:

- waits on `sem_empty`
- acquires mutex
- enqueues message
- releases mutex
- signals `sem_full`

Consumer:

- waits on `sem_full`
- acquires mutex
- dequeues message
- releases mutex
- signals `sem_empty`

This eliminates busy waiting and minimizes CPU utilization.

---

### Robust Mutex Recovery

The framework uses **PTHREAD_MUTEX_ROBUST** to tolerate unexpected producer termination.

If a process exits while holding the mutex, subsequent processes recover ownership through:

- `EOWNERDEAD`
- `pthread_mutex_consistent()`

allowing execution to continue safely.

---

## Technologies

- C
- Linux
- System V IPC
- Shared Memory
- POSIX Threads
- POSIX Semaphores
- Robust Mutexes
- Concurrent Programming

---

## Build

```bash
gcc server.c -o server -lpthread

gcc Chatroom.c -o Chatroom -lpthread
```

---

## Run

Start the consumer:

```bash
./server
```

Launch one or more producer processes:

```bash
./Chatroom
```

Each producer registers with the shared-memory communication framework before publishing messages to the shared circular queue.

---

## Learning Outcomes

- Inter-Process Communication
- Concurrent Programming
- Producer-Consumer Synchronization
- Shared Memory Systems
- Circular Buffer Design
- POSIX Semaphores
- Robust Mutex Recovery
- Linux Systems Programming
- Race Condition Prevention
- Fault-Tolerant Synchronization
