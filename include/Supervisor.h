#ifndef SUPERVISOR_H
#define SUPERVISOR_H

#include "Common.h"
#include "ProducerConsumer.h"
#include "ReaderWriter.h"
#include "DiningPhilosophers.h"

class Supervisor {
private:
    std::atomic<bool> running;
    std::thread monitor_thread;
    
    ProducerConsumer* pc_module;
    ReaderWriter* rw_module;
    DiningPhilosophers* dp_module;
    
    std::atomic<int> deadlock_count;
    std::atomic<int> starvation_count;
    std::atomic<int> recovery_count;

    void monitorSystem();
    void performRecovery(const std::string& issue_type);

public:
    Supervisor(ProducerConsumer* pc, ReaderWriter* rw, DiningPhilosophers* dp);
    ~Supervisor();
    
    void start();
    void stop();
    void displayStatistics();
    
    // Methods for modules to report issues
    void incrementDeadlock();
    void incrementStarvation();
    void incrementRecovery();
    
    // Getters for statistics
    int getDeadlockCount() const { return deadlock_count.load(); }
    int getStarvationCount() const { return starvation_count.load(); }
    int getRecoveryCount() const { return recovery_count.load(); }
};

#endif // SUPERVISOR_H
