#ifndef DINING_PHILOSOPHERS_H
#define DINING_PHILOSOPHERS_H

#include "Common.h"
#include "SharedMemory.h"

// Forward declaration
class Supervisor;

class DiningPhilosophers {
private:
    PhilosopherState* shared_state;
    Semaphore* forks[NUM_PHILOSOPHERS];
    std::mutex state_mutex;
    std::atomic<bool> running;
    std::vector<std::thread> philosophers;
    Supervisor* supervisor;

    void philosopherTask(int id);
    void think(int id);
    void pickupForks(int id);
    void eat(int id);
    void putdownForks(int id);
    bool checkDeadlock();

public:
    DiningPhilosophers();
    ~DiningPhilosophers();
    
    void start();
    void stop();
    void displayStatus();
    void detectAndRecover();
    void setSupervisor(Supervisor* sup) { supervisor = sup; }
};

#endif // DINING_PHILOSOPHERS_H
