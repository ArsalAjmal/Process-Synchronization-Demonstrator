#ifndef SHARED_MEMORY_H
#define SHARED_MEMORY_H

#include "Common.h"

// Shared Buffer Structure for Producer-Consumer
struct SharedBuffer {
    int buffer[BUFFER_SIZE];
    int count;
    int in;
    int out;
    std::atomic<int> page_faults;
    
    SharedBuffer() : count(0), in(0), out(0), page_faults(0) {
        std::memset(buffer, 0, sizeof(buffer));
    }
};

// Shared State for Reader-Writer
struct ReaderWriterState {
    int data;
    int reader_count;
    std::atomic<int> total_reads;
    std::atomic<int> total_writes;
    
    ReaderWriterState() : data(0), reader_count(0), total_reads(0), total_writes(0) {}
};

// Shared State for Dining Philosophers
struct PhilosopherState {
    enum State { THINKING, HUNGRY, EATING };
    State state[NUM_PHILOSOPHERS];
    std::atomic<int> meals_eaten[NUM_PHILOSOPHERS];
    std::atomic<long long> last_meal_time[NUM_PHILOSOPHERS];
    
    PhilosopherState() {
        for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
            state[i] = THINKING;
            meals_eaten[i] = 0;
            last_meal_time[i] = 0;
        }
    }
};

// Semaphore Wrapper Class
class Semaphore {
private:
    sem_t semaphore;

public:
    Semaphore(int initial_value = 1);
    ~Semaphore();
    void wait();
    bool tryWait();
    void signal();
    int getValue();
};

#endif // SHARED_MEMORY_H
