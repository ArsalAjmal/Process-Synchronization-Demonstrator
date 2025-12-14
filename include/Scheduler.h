#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "Common.h"

struct Process {
    int id;
    std::string name;
    ProblemType type;
    ProcessState state;
    int quantum_remaining;
    long long total_cpu_time;
    int context_switches;
    
    Process(int pid, const std::string& pname, ProblemType ptype) 
        : id(pid), name(pname), type(ptype), state(READY), 
          quantum_remaining(TIME_QUANTUM), total_cpu_time(0), context_switches(0) {}
};

class RoundRobinScheduler {
private:
    std::queue<int> ready_queue;  // Store indices instead of pointers
    std::vector<Process> all_processes;
    std::mutex scheduler_mutex;
    std::atomic<bool> running;
    std::thread scheduler_thread;
    int current_process_id;
    
    void scheduleNext();
    void contextSwitch(int next_id);

public:
    RoundRobinScheduler();
    ~RoundRobinScheduler();
    
    void addProcess(const std::string& name, ProblemType type);
    void start();
    void stop();
    void displayStatus();
    void run();
};

#endif // SCHEDULER_H
