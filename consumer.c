// Ben Burchett
// ==============================================
// consumer.c - Consumer process
// ==============================================

#include "buffer.h"

shared_buffer_t* buffer = NULL;
sem_t* mutex = SEM_FAILED;
sem_t* empty = SEM_FAILED;
sem_t* full  = SEM_FAILED;
int shm_id = -1;
int registered = 0;

void cleanup(void) {
    int remove_resources = 0;

    if (buffer != NULL && mutex != SEM_FAILED && registered) {
        if (sem_wait(mutex) == -1) {
            perror("sem_wait(mutex) during cleanup");
        } else {
            buffer->active_processes--;
            if (buffer->active_processes <= 0) {
                remove_resources = 1;
            }
            if (sem_post(mutex) == -1) {
                perror("sem_post(mutex) during cleanup");
            }
        }
    }

    if (buffer != NULL) {
        shmdt(buffer);
        buffer = NULL;
    }

    if (mutex != SEM_FAILED) sem_close(mutex);
    if (empty != SEM_FAILED) sem_close(empty);
    if (full  != SEM_FAILED) sem_close(full);

    if (remove_resources) {
        sem_unlink(SEM_MUTEX);
        sem_unlink(SEM_EMPTY);
        sem_unlink(SEM_FULL);
        if (shm_id != -1) shmctl(shm_id, IPC_RMID, NULL);
    }
}

void signal_handler(int sig) {
    printf("\nConsumer: Caught signal %d, cleaning up...\n", sig);
    cleanup();
    exit(0);
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <consumer_id> <num_items>\n", argv[0]);
        exit(1);
    }

    int consumer_id = atoi(argv[1]);
    int num_items = atoi(argv[2]);

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    srand(time(NULL) + consumer_id * 100);

    shm_id = shmget(SHM_KEY, sizeof(shared_buffer_t), 0666);
    if (shm_id == -1) {
        perror("shmget");
        exit(1);
    }

    buffer = (shared_buffer_t *)shmat(shm_id, NULL, 0);
    if (buffer == (void *)-1) {
        perror("shmat");
        buffer = NULL;
        exit(1);
    }

    mutex = sem_open(SEM_MUTEX, 0);
    empty = sem_open(SEM_EMPTY, 0);
    full  = sem_open(SEM_FULL,  0);

    if (mutex == SEM_FAILED || empty == SEM_FAILED || full == SEM_FAILED) {
        perror("sem_open");
        cleanup();
        exit(1);
    }

    if (sem_wait(mutex) == -1) {
        perror("sem_wait(mutex)");
        cleanup();
        exit(1);
    }
    buffer->active_processes++;
    registered = 1;
    if (sem_post(mutex) == -1) {
        perror("sem_post(mutex)");
        cleanup();
        exit(1);
    }

    printf("Consumer %d: Starting to consume %d items\n", consumer_id, num_items);

    for (int i = 0; i < num_items; i++) {
        if (sem_wait(full) == -1) {
            perror("sem_wait(full)");
            cleanup();
            exit(1);
        }

        if (sem_wait(mutex) == -1) {
            perror("sem_wait(mutex)");
            sem_post(full);
            cleanup();
            exit(1);
        }

        item_t item = buffer->buffer[buffer->tail];
        buffer->tail = (buffer->tail + 1) % BUFFER_SIZE;
        buffer->count--;

        if (sem_post(mutex) == -1) {
            perror("sem_post(mutex)");
            cleanup();
            exit(1);
        }

        if (sem_post(empty) == -1) {
            perror("sem_post(empty)");
            cleanup();
            exit(1);
        }

        printf("Consumer %d: Consumed value %d from Producer %d\n",
               consumer_id, item.value, item.producer_id);
        usleep(rand() % 100000);
    }

    printf("Consumer %d: Finished consuming %d items\n", consumer_id, num_items);

    cleanup();
    return 0;
}
