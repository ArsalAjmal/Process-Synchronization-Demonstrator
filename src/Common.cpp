#include "../include/Common.h"

std::mutex Logger::log_mutex;
std::ofstream Logger::log_file;
bool Logger::initialized = false;

void Logger::init(const std::string& filename) {
    std::lock_guard<std::mutex> lock(log_mutex);
    if (!initialized) {
        log_file.open(filename, std::ios::out | std::ios::app);
        if (!log_file.is_open()) {
            std::cerr << "ERROR: Could not open log file: " << filename << std::endl;
            std::cerr << "Continuing without file logging..." << std::endl;
        }
        initialized = true;
        // Write directly without calling log() to avoid recursive lock
        if (log_file.is_open()) {
            log_file << "[" << getCurrentTime() << "] === Simulation Started ===" << std::endl;
            log_file.flush();
        }
        std::cout << "[" << getCurrentTime() << "] === Simulation Started ===" << std::endl;
        std::cout.flush();
    }
}

void Logger::log(const std::string& message) {
    std::lock_guard<std::mutex> lock(log_mutex);
    if (log_file.is_open()) {
        log_file << "[" << getCurrentTime() << "] " << message << std::endl;
        log_file.flush();
    }
    std::cout << "[" << getCurrentTime() << "] " << message << std::endl;
    std::cout.flush();
}

void Logger::logDeadlock(const std::string& details) {
    std::lock_guard<std::mutex> lock(log_mutex);
    std::string msg = "*** DEADLOCK DETECTED *** " + details;
    if (log_file.is_open()) {
        log_file << "[" << getCurrentTime() << "] " << msg << std::endl;
    }
    std::cerr << "\033[1;31m[" << getCurrentTime() << "] " << msg << "\033[0m" << std::endl;
}

void Logger::logStarvation(const std::string& details) {
    std::lock_guard<std::mutex> lock(log_mutex);
    std::string msg = "*** STARVATION DETECTED *** " + details;
    if (log_file.is_open()) {
        log_file << "[" << getCurrentTime() << "] " << msg << std::endl;
    }
    std::cerr << "\033[1;33m[" << getCurrentTime() << "] " << msg << "\033[0m" << std::endl;
}

void Logger::close() {
    std::lock_guard<std::mutex> lock(log_mutex);
    if (log_file.is_open()) {
        log("=== Simulation Ended ===");
        log_file.close();
    }
}

std::string getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

void sleepMs(int milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}
