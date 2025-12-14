#include "../include/Scheduler.h"

RoundRobinScheduler::RoundRobinScheduler() : running(false), current_process_id(-1) {
}

RoundRobinScheduler::~RoundRobinScheduler() {
    stop();
}

void RoundRobinScheduler::addProcess(const std::string& name, ProblemType type) {
    std::lock_guard<std::mutex> lock(scheduler_mutex);
    int pid = all_processes.size();
    all_processes.emplace_back(pid, name, type);
    ready_queue.push(pid);  // Store index, not pointer
    Logger::log("Scheduler: Added process " + name + " (PID: " + std::to_string(pid) + ")");
}

void RoundRobinScheduler::start() {
    running = true;
    Logger::log("Round-Robin Scheduler: Starting with time quantum " + 
               std::to_string(TIME_QUANTUM) + "ms");
    scheduler_thread = std::thread(&RoundRobinScheduler::run, this);
}

void RoundRobinScheduler::stop() {
    if (running) {
        running = false;
        if (scheduler_thread.joinable()) {
            scheduler_thread.join();
        }
        Logger::log("Round-Robin Scheduler: Stopped");
    }
}

void RoundRobinScheduler::run() {
    while (running) {
        scheduleNext();
        sleepMs(TIME_QUANTUM);
    }
}

void RoundRobinScheduler::scheduleNext() {
    std::lock_guard<std::mutex> lock(scheduler_mutex);
    
    if (ready_queue.empty()) {
        return;
    }
    
    int next_id = ready_queue.front();
    ready_queue.pop();
    
    if (next_id < 0 || next_id >= (int)all_processes.size()) {
        return;  // Invalid index
    }
    
    Process& next_process = all_processes[next_id];
    
    if (current_process_id != next_id) {
        contextSwitch(next_id);
    }
    
    // Simulate process execution
    next_process.state = RUNNING;
    next_process.total_cpu_time += TIME_QUANTUM;
    next_process.quantum_remaining -= TIME_QUANTUM;
    
    std::string type_str;
    switch (next_process.type) {
        case PRODUCER_CONSUMER: type_str = "Producer-Consumer"; break;
        case READER_WRITER: type_str = "Reader-Writer"; break;
        case DINING_PHILOSOPHERS: type_str = "Dining-Philosophers"; break;
    }
    
    Logger::log("Scheduler: Running " + next_process.name + 
               " (" + type_str + ") | CPU time: " + 
               std::to_string(next_process.total_cpu_time) + "ms");
    
    // Reset quantum and move to back of queue
    next_process.quantum_remaining = TIME_QUANTUM;
    next_process.state = READY;
    ready_queue.push(next_id);
    
    current_process_id = next_id;
}

void RoundRobinScheduler::contextSwitch(int next_id) {
    if (current_process_id >= 0 && current_process_id < (int)all_processes.size()) {
        all_processes[current_process_id].context_switches++;
    }
    
    if (next_id >= 0 && next_id < (int)all_processes.size()) {
        all_processes[next_id].context_switches++;
        Logger::log("Scheduler: Context switch to " + all_processes[next_id].name + 
                   " (Total switches: " + std::to_string(all_processes[next_id].context_switches) + ")");
    }
}

void RoundRobinScheduler::displayStatus() {
    std::lock_guard<std::mutex> lock(scheduler_mutex);
    std::cout << "\n--- Scheduler Status ---" << std::endl;
    std::cout << "Time Quantum: " << TIME_QUANTUM << "ms" << std::endl;
    std::cout << "Processes in queue: " << ready_queue.size() << std::endl;
    std::cout << "\nAll Processes:" << std::endl;
    for (const auto& proc : all_processes) {
        std::cout << "  PID " << proc.id << " (" << proc.name << "): "
                  << "CPU time: " << proc.total_cpu_time << "ms, "
                  << "Context switches: " << proc.context_switches << std::endl;
    }
}
