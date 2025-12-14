#ifndef COMMON_H
#define COMMON_H

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <semaphore.h>
#include <vector>
#include <queue>
#include <chrono>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <unistd.h>
#include <atomic>
#include <cstring>

// Configuration Constants
const int BUFFER_SIZE = 5;
const int NUM_PRODUCERS = 2;
const int NUM_CONSUMERS = 2;
const int NUM_READERS = 3;
const int NUM_WRITERS = 2;
const int NUM_PHILOSOPHERS = 5;
const int TIME_QUANTUM = 100; // milliseconds
const int MAX_WAIT_TIME = 5000; // milliseconds for starvation detection
const int SIMULATION_DURATION = 30; // seconds

// Process States
enum ProcessState {
    READY,
    RUNNING,
    WAITING,
    BLOCKED,
    TERMINATED
};

// Synchronization Problem Types
enum ProblemType {
    PRODUCER_CONSUMER,
    READER_WRITER,
    DINING_PHILOSOPHERS
};

// Logger Class
class Logger {
private:
    static std::mutex log_mutex;
    static std::ofstream log_file;
    static bool initialized;

public:
    static void init(const std::string& filename);
    static void log(const std::string& message);
    static void logDeadlock(const std::string& details);
    static void logStarvation(const std::string& details);
    static void close();
};

// Utility Functions
std::string getCurrentTime();
void sleepMs(int milliseconds);

#endif // COMMON_H
