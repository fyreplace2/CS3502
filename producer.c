// Ben Burchett
// ==============================================
// producer.c - Producer process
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
    printf("\nProducer: Caught signal %d, cleaning up...\n", sig);
    cleanup();
    exit(0);
}

sem_t* open_existing_semaphore(const char* name) {
    sem_t* sem = SEM_FAILED;

    for (int tries = 0; tries < 50; tries++) {
        sem = sem_open(name, 0);
        if (sem != SEM_FAILED) {
            return sem;
        }
        usleep(10000);
    }

    return SEM_FAILED;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <producer_id> <num_items>\n", argv[0]);
        exit(1);
    }

    int producer_id = atoi(argv[1]);
    int num_items = atoi(argv[2]);
    int created_shm = 0;

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    srand(time(NULL) + producer_id * 100);

    
    shm_id = shmget(SHM_KEY, sizeof(shared_buffer_t), IPC_CREAT | IPC_EXCL | 0666);
    if (shm_id == -1) {
        if (errno == EEXIST) {
            shm_id = shmget(SHM_KEY, sizeof(shared_buffer_t), 0666);
            if (shm_id == -1) {
                perror("shmget existing");
                exit(1);
            }
        } else {
            perror("shmget create");
            exit(1);
        }
    } else {
        created_shm = 1;
    }

    buffer = (shared_buffer_t *)shmat(shm_id, NULL, 0);
    if (buffer == (void *)-1) {
        perror("shmat");
        buffer = NULL;
        exit(1);
    }

    if (created_shm) {
        buffer->head = 0;
        buffer->tail = 0;
        buffer->count = 0;
        buffer->active_processes = 0;

     
        sem_unlink(SEM_MUTEX);
        sem_unlink(SEM_EMPTY);
        sem_unlink(SEM_FULL);

        mutex = sem_open(SEM_MUTEX, O_CREAT | O_EXCL, 0666, 1);
        empty = sem_open(SEM_EMPTY, O_CREAT | O_EXCL, 0666, BUFFER_SIZE);
        full  = sem_open(SEM_FULL,  O_CREAT | O_EXCL, 0666, 0);
    } else {
        mutex = open_existing_semaphore(SEM_MUTEX);
        empty = open_existing_semaphore(SEM_EMPTY);
        full  = open_existing_semaphore(SEM_FULL);
    }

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

    printf("Producer %d: Starting to produce %d items\n", producer_id, num_items);

    for (int i = 0; i < num_items; i++) {
        item_t item;
        item.value = producer_id * 1000 + i;
        item.producer_id = producer_id;

        if (sem_wait(empty) == -1) {
            perror("sem_wait(empty)");
            cleanup();
            exit(1);
        }

        if (sem_wait(mutex) == -1) {
            perror("sem_wait(mutex)");
            sem_post(empty);
            cleanup();
            exit(1);
        }

        buffer->buffer[buffer->head] = item;
        buffer->head = (buffer->head + 1) % BUFFER_SIZE;
        buffer->count++;

        if (sem_post(mutex) == -1) {
            perror("sem_post(mutex)");
            cleanup();
            exit(1);
        }

        if (sem_post(full) == -1) {
            perror("sem_post(full)");
            cleanup();
            exit(1);
        }

        printf("Producer %d: Produced value %d\n", producer_id, item.value);
        usleep(rand() % 100000);
    }

    printf("Producer %d: Finished producing %d items\n", producer_id, num_items);

    cleanup();
    return 0;
}
