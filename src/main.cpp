#include "../include/Common.h"
#include "../include/ProducerConsumer.h"
#include "../include/ReaderWriter.h"
#include "../include/DiningPhilosophers.h"
#include "../include/Scheduler.h"
#include "../include/Supervisor.h"
#include <csignal>

// Global flag for graceful shutdown
std::atomic<bool> shutdown_requested(false);

void signalHandler(int signum) {
    std::cout << "\n\nInterrupt signal (" << signum << ") received. Shutting down gracefully...\n" << std::endl;
    shutdown_requested = true;
}

void printHeader() {
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║   OPERATING SYSTEM PROCESS SYNCHRONIZATION DEMONSTRATOR   ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n";
    std::cout << "\n";
    std::cout << "Group Members:\n";
    std::cout << "  1. Maham Kamran Mirza (233798)\n";
    std::cout << "  2. Arsal Ajmal (233503)\n";
    std::cout << "  3. Mahneen Kamran Mirza (233555)\n";
    std::cout << "  4. Abdullah Nadeem (233577)\n";
    std::cout << "\n";
    std::cout << "Demonstration includes:\n";
    std::cout << "  • Producer-Consumer Problem (with bounded buffer)\n";
    std::cout << "  • Reader-Writer Problem (readers preference)\n";
    std::cout << "  • Dining Philosophers Problem (with deadlock prevention)\n";
    std::cout << "  • Round-Robin Process Scheduling\n";
    std::cout << "  • Deadlock & Starvation Detection\n";
    std::cout << "  • Memory Paging Simulation\n";
    std::cout << "\n";
    std::cout << "════════════════════════════════════════════════════════════\n\n";
}

void displayMenu() {
    std::cout << "\n╔═══════════════════════════╗\n";
    std::cout << "║     SIMULATION MENU       ║\n";
    std::cout << "╚═══════════════════════════╝\n";
    std::cout << "1. Run Full Simulation (" << SIMULATION_DURATION << " seconds)\n";
    std::cout << "2. Run Producer-Consumer Only\n";
    std::cout << "3. Run Reader-Writer Only\n";
    std::cout << "4. Run Dining Philosophers Only\n";
    std::cout << "5. Exit\n";
    std::cout << "\nEnter your choice: ";
}

void runFullSimulation() {
    std::cout << "\n";
    std::cout << "════════════════════════════════════════════════════════════\n";
    std::cout << "  INITIALIZING SIMULATION - Please wait 2-3 seconds...\n";
    std::cout << "════════════════════════════════════════════════════════════\n\n";
    std::cout.flush();
    
    // Initialize logger
    std::cout << "[1/5] Initializing logger..." << std::flush;
    std::string log_filename = "logs/simulation_" + 
                               std::to_string(std::time(nullptr)) + ".log";
    try {
        Logger::init(log_filename);
        std::cout << " ✓ Done\n" << std::flush;
    } catch (const std::exception& e) {
        std::cout << " ✗ Failed: " << e.what() << "\n";
        std::cout << "Continuing without logging...\n" << std::flush;
    }
    
    // Create synchronization modules
    std::cout << "[2/5] Creating synchronization modules..." << std::flush;
    ProducerConsumer* pc = new ProducerConsumer();
    ReaderWriter* rw = new ReaderWriter();
    DiningPhilosophers* dp = new DiningPhilosophers();
    std::cout << " ✓ Done\n" << std::flush;
    
    // Create scheduler
    std::cout << "[3/5] Creating scheduler..." << std::flush;
    RoundRobinScheduler* scheduler = new RoundRobinScheduler();
    scheduler->addProcess("Producer-Consumer-System", PRODUCER_CONSUMER);
    scheduler->addProcess("Reader-Writer-System", READER_WRITER);
    scheduler->addProcess("Dining-Philosophers-System", DINING_PHILOSOPHERS);
    std::cout << " ✓ Done\n" << std::flush;
    
    // Create supervisor
    std::cout << "[4/5] Creating supervisor..." << std::flush;
    Supervisor* supervisor = new Supervisor(pc, rw, dp);
    // Link supervisor to modules so they can report issues
    rw->setSupervisor(supervisor);
    dp->setSupervisor(supervisor);
    std::cout << " ✓ Done\n" << std::flush;
    
    // Start all modules
    std::cout << "[5/5] Starting threads (this may take 2-3 seconds)..." << std::flush;
    pc->start();
    rw->start();
    dp->start();
    scheduler->start();
    supervisor->start();
    std::cout << " ✓ Done\n\n" << std::flush;
    
    std::cout << "════════════════════════════════════════════════════════════\n";
    std::cout << "  🚀 SIMULATION RUNNING - Output will appear below\n";
    std::cout << "  ⏱️  Duration: " << SIMULATION_DURATION << " seconds\n";
    std::cout << "  ⚠️  WARNING: Very verbose output (100+ lines/second)\n";
    std::cout << "  ⌨️  Press Ctrl+C to stop early\n";
    std::cout << "════════════════════════════════════════════════════════════\n\n";
    std::cout.flush();
    
    // Give threads a moment to start logging
    sleepMs(500);
    
    // Run simulation
    int elapsed = 0;
    while (elapsed < SIMULATION_DURATION && !shutdown_requested) {
        sleepMs(1000);
        elapsed++;
        
        if (elapsed % 10 == 0) {
            std::cout << "\n[INFO] Elapsed time: " << elapsed << "s / " 
                      << SIMULATION_DURATION << "s\n" << std::endl;
        }
    }
    
    // Stop all modules
    std::cout << "\n[INFO] Stopping simulation...\n" << std::flush;
    
    std::cout << "[1/5] Stopping supervisor..." << std::flush;
    supervisor->stop();
    sleepMs(100);
    std::cout << " ✓\n" << std::flush;
    
    std::cout << "[2/5] Stopping scheduler..." << std::flush;
    scheduler->stop();
    sleepMs(100);
    std::cout << " ✓\n" << std::flush;
    
    std::cout << "[3/5] Stopping dining philosophers..." << std::flush;
    dp->stop();
    sleepMs(100);
    std::cout << " ✓\n" << std::flush;
    
    std::cout << "[4/5] Stopping reader-writer..." << std::flush;
    rw->stop();
    sleepMs(100);
    std::cout << " ✓\n" << std::flush;
    
    std::cout << "[5/5] Stopping producer-consumer..." << std::flush;
    pc->stop();
    sleepMs(100);
    std::cout << " ✓\n\n" << std::flush;
    
    // Display final status
    std::cout << "\n\n";
    std::cout << "╔════════════════════════════════════════════════╗\n";
    std::cout << "║         FINAL SIMULATION REPORT                ║\n";
    std::cout << "╚════════════════════════════════════════════════╝\n";
    
    pc->displayStatus();
    rw->displayStatus();
    dp->displayStatus();
    scheduler->displayStatus();
    supervisor->displayStatistics();
    
    std::cout << "\n[INFO] Log file saved to: " << log_filename << std::endl;
    
    // Cleanup with error handling
    std::cout << "\n[INFO] Cleaning up..." << std::flush;
    try {
        delete supervisor;
        delete scheduler;
        delete dp;
        delete rw;
        delete pc;
        std::cout << " ✓\n" << std::flush;
    } catch (const std::exception& e) {
        std::cout << " (with warnings)\n" << std::flush;
        std::cerr << "Cleanup warning: " << e.what() << std::endl;
    }
    
    Logger::close();
    std::cout << "\n[INFO] Simulation completed successfully!\n" << std::endl;
}

void runProducerConsumerOnly() {
    std::cout << "\n[INFO] Starting Producer-Consumer simulation...\n" << std::endl;
    
    Logger::init("logs/producer_consumer.log");
    ProducerConsumer pc;
    pc.start();
    
    std::cout << "[INFO] Press Ctrl+C to stop...\n" << std::endl;
    
    int elapsed = 0;
    while (elapsed < 15 && !shutdown_requested) {
        sleepMs(1000);
        elapsed++;
    }
    
    pc.stop();
    pc.displayStatus();
    Logger::close();
    
    std::cout << "\n[INFO] Producer-Consumer simulation completed!\n" << std::endl;
}

void runReaderWriterOnly() {
    std::cout << "\n[INFO] Starting Reader-Writer simulation...\n" << std::endl;
    
    Logger::init("logs/reader_writer.log");
    ReaderWriter rw;
    Supervisor supervisor(nullptr, &rw, nullptr);
    rw.setSupervisor(&supervisor);
    
    rw.start();
    supervisor.start();
    
    std::cout << "[INFO] Press Ctrl+C to stop...\n" << std::endl;
    
    int elapsed = 0;
    while (elapsed < 15 && !shutdown_requested) {
        sleepMs(1000);
        elapsed++;
    }
    
    supervisor.stop();
    rw.stop();
    rw.displayStatus();
    supervisor.displayStatistics();
    Logger::close();
    
    std::cout << "\n[INFO] Reader-Writer simulation completed!\n" << std::endl;
}

void runDiningPhilosophersOnly() {
    std::cout << "\n[INFO] Starting Dining Philosophers simulation...\n" << std::endl;
    
    Logger::init("logs/dining_philosophers.log");
    DiningPhilosophers dp;
    Supervisor supervisor(nullptr, nullptr, &dp);
    dp.setSupervisor(&supervisor);
    
    dp.start();
    supervisor.start();
    
    std::cout << "[INFO] Press Ctrl+C to stop...\n" << std::endl;
    
    int elapsed = 0;
    while (elapsed < 15 && !shutdown_requested) {
        sleepMs(1000);
        elapsed++;
        if (elapsed % 3 == 0) {
            dp.detectAndRecover();
        }
    }
    
    supervisor.stop();
    dp.stop();
    dp.displayStatus();
    supervisor.displayStatistics();
    Logger::close();
    
    std::cout << "\n[INFO] Dining Philosophers simulation completed!\n" << std::endl;
}

int main() {
    // Setup signal handler for graceful shutdown
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // Seed random number generator
    srand(time(nullptr));
    
    printHeader();
    
    int choice;
    bool running = true;
    
    while (running && !shutdown_requested) {
        displayMenu();
        std::cin >> choice;
        
        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "\n[ERROR] Invalid input. Please enter a number.\n" << std::endl;
            continue;
        }
        
        shutdown_requested = false;
        
        switch (choice) {
            case 1:
                runFullSimulation();
                break;
            case 2:
                runProducerConsumerOnly();
                break;
            case 3:
                runReaderWriterOnly();
                break;
            case 4:
                runDiningPhilosophersOnly();
                break;
            case 5:
                running = false;
                std::cout << "\n[INFO] Exiting simulation. Goodbye!\n" << std::endl;
                break;
            default:
                std::cout << "\n[ERROR] Invalid choice. Please select 1-5.\n" << std::endl;
        }
    }
    
    return 0;
}
