// Ben Burchett
// ==============================================
// buffer.h - Shared definitions
// ==============================================

#ifndef BUFFER_H
#define BUFFER_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <errno.h>

#define BUFFER_SIZE 10
#define SHM_KEY 0x1234
#define SEM_MUTEX "/sem_mutex"
#define SEM_EMPTY "/sem_empty"
#define SEM_FULL  "/sem_full"


typedef struct {
    int value;
    int producer_id;
} item_t;


typedef struct {
    item_t buffer[BUFFER_SIZE];
    int head;             // next write position (producer)
    int tail;             // next read position (consumer)
    int count;            // number of items currently in buffer
    int active_processes; // used so only the last process removes IPC resources
} shared_buffer_t;

#endif
