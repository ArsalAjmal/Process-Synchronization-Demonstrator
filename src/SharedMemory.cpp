#include "../include/SharedMemory.h"

// Semaphore Implementation
Semaphore::Semaphore(int initial_value) {
    sem_init(&semaphore, 0, initial_value);
}

Semaphore::~Semaphore() {
    sem_destroy(&semaphore);
}

void Semaphore::wait() {
    sem_wait(&semaphore);
}

bool Semaphore::tryWait() {
    return sem_trywait(&semaphore) == 0;
}

void Semaphore::signal() {
    sem_post(&semaphore);
}

int Semaphore::getValue() {
    int value;
    sem_getvalue(&semaphore, &value);
    return value;
}
