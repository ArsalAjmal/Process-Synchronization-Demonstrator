#include "../include/Supervisor.h"

Supervisor::Supervisor(ProducerConsumer* pc, ReaderWriter* rw, DiningPhilosophers* dp)
    : running(false), pc_module(pc), rw_module(rw), dp_module(dp),
      deadlock_count(0), starvation_count(0), recovery_count(0) {
}

Supervisor::~Supervisor() {
    stop();
}

void Supervisor::start() {
    running = true;
    Logger::log("Supervisor: Starting system monitoring...");
    monitor_thread = std::thread(&Supervisor::monitorSystem, this);
}

void Supervisor::stop() {
    if (running) {
        running = false;
        if (monitor_thread.joinable()) {
            monitor_thread.join();
        }
        Logger::log("Supervisor: Monitoring stopped");
    }
}

void Supervisor::monitorSystem() {
    int check_count = 0;
    
    while (running) {
        sleepMs(2000); // Check every 2 seconds
        check_count++;
        
        Logger::log("Supervisor: Monitoring check #" + std::to_string(check_count));
        
        // Check Reader-Writer for starvation
        if (rw_module) {
            rw_module->checkStarvation();
        }
        
        // Check Dining Philosophers for deadlock
        if (dp_module) {
            dp_module->detectAndRecover();
        }
        
        // Display status every 5 checks
        if (check_count % 5 == 0) {
            std::cout << "\n========================================" << std::endl;
            std::cout << "   SYSTEM STATUS REPORT (Check #" << check_count << ")" << std::endl;
            std::cout << "========================================" << std::endl;
            
            if (pc_module) pc_module->displayStatus();
            if (rw_module) rw_module->displayStatus();
            if (dp_module) dp_module->displayStatus();
            
            displayStatistics();
        }
    }
}

void Supervisor::performRecovery(const std::string& issue_type) {
    recovery_count++;
    Logger::log("Supervisor: Performing recovery for " + issue_type + 
               " (Recovery #" + std::to_string(recovery_count.load()) + ")");
    
    // In a real system, this would restart processes or release resources
    // For simulation, we just log the recovery action
    sleepMs(500);
    Logger::log("Supervisor: Recovery completed");
}

void Supervisor::displayStatistics() {
    std::cout << "\n--- Supervisor Statistics ---" << std::endl;
    std::cout << "Deadlocks detected: " << deadlock_count << std::endl;
    std::cout << "Starvations detected: " << starvation_count << std::endl;
    std::cout << "Recovery actions: " << recovery_count << std::endl;
}

void Supervisor::incrementDeadlock() {
    deadlock_count++;
    Logger::log("Supervisor: Deadlock count incremented to " + 
               std::to_string(deadlock_count.load()));
}

void Supervisor::incrementStarvation() {
    starvation_count++;
    Logger::log("Supervisor: Starvation count incremented to " + 
               std::to_string(starvation_count.load()));
}

void Supervisor::incrementRecovery() {
    recovery_count++;
    Logger::log("Supervisor: Recovery count incremented to " + 
               std::to_string(recovery_count.load()));
}
